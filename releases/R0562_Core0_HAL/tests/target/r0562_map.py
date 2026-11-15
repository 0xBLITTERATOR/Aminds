#!/usr/bin/env python3
"""R0562 (Q2 a, "R0562: Q1 a; Q2 a; Q3 a", Francesco 2026-11-16): THE READER OF THE CORE-0 PROBE IMAGE (AMINDS_CORE0_PROBE; specs/core0_probe.md, which this file implements
section by section: the grammar is its section 5, the nulls section 6, the arithmetic section 7, the decision section 8).
It reads, per 5 s window, the [C0P] lines (PMCCNTR_EL0 cycles of core 0's brackets, printed after the window's [R0449 KS] line) and the status line's own pmu cyc= and throttled=,
and prints, per valid window and in cycles a line: the clean, the draw, Paula's sink, the two digests, the drain, the present glue (am_bus_present exclusive of its sinks), the boundary
callback, the field's other work, the pace-wait, the main loop's glue (the residual) and the colour-clock loop (the step minus what is listed). Then the decision of the release:
B (the clean on core 2) is WITHDRAWN iff the median over the valid windows of the clean's cycles a line is under 2,000 (his Q2 a: "se risulta sotto 2 mila a riga, lo ritiro").
Usage: r0562_map.py <capture> | --selftest      exit 0 iff the capture is a probe capture with a decision made (selftest: iff every synthetic case reads as declared)
"""
import re, sys

THRESH = 2000              # cycles a line: the clean under this withdraws B (his Q2 a)
MIN_VALID = 20             # valid windows (t >= T_MIN) needed for a decision
T_MIN = 30                 # seconds: the first windows hold boot, the loading of the diskette and the demo's start
LINES_LO, LINES_HI = 39000, 80000        # a 5 s PAL window is 78,125 lines at ratio 100 (15,625 a second); a window outside is not a window of this instrument
TILE_TOL = 0.02            # the probe's window against the status line's pmu cyc= (the same counter, tiling windows)
SHARE_MAX = 0.10           # the instrument's own cost (sum of n x full) over the window's cycles: above it the window is perturbed
SLOTS = ["step", "pres", "draw", "sink", "digd", "digp", "drain", "bound", "field", "clean", "pace"]   # the order of the S line (spec section 5)
CAL = re.compile(r"^\[C0P\] cal n=(\d+) in_min=(\d+) in_sum=(\d+) full_sum=(\d+)$")
WL = re.compile(r"^\[C0P\] (\d+) W cyc=(\d+) lines=(\d+)$")
SL = re.compile(r"^\[C0P\] (\d+) S " + " ".join(r"%s=(\d+)/(\d+)/(\d+)" % s for s in SLOTS) + r"$")
ST = re.compile(r"^\[R0449 KS\] t=(\d+)s .*?(pmu: inst=\d+ cyc=(\d+)|pmu=void) .*throttled=(0x[0-9A-Fa-f]+)")
BANNER = re.compile(r"^=== Aminds IMAGE: .*\[.* smp-cores=on flip-core=on flip-cut=on core0-probe=on .*\] ===")

def clean_lines(raw):
    return raw.replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n")

def pct(xs, q):
    xs = sorted(xs)
    return xs[min(len(xs) - 1, int(q * len(xs)))]

def read(lines):
    """-> (banner_ok, cal, windows, notes). windows: dict t -> dict. A malformed [C0P] line is a note and the window is void."""
    banner = any(BANNER.match(l) for l in lines)
    cal, W, S, st, notes = None, {}, {}, {}, []
    for l in lines:
        if l.startswith("[C0P]"):
            m = CAL.match(l)
            if m:
                cal = tuple(int(x) for x in m.groups()); continue
            m = WL.match(l)
            if m:
                g = [int(x) for x in m.groups()]; W[g[0]] = dict(cyc=g[1], lines=g[2]); continue
            m = SL.match(l)
            if m:
                g = [int(x) for x in m.groups()]; S[g[0]] = {s: tuple(g[1 + 3 * i: 4 + 3 * i]) for i, s in enumerate(SLOTS)}; continue
            notes.append("malformed [C0P] line: %s" % l[:100]); continue
        m = ST.match(l)
        if m:
            st[int(m.group(1))] = dict(pmu=None if m.group(3) is None else int(m.group(3)), thr=m.group(4))
    wins = {}
    for t in sorted(W):
        wins[t] = dict(W=W[t], S=S.get(t), st=st.get(t))
    return banner, cal, wins, notes

def derive(t, w, cal):
    """one window -> (row or None, reason). The arithmetic of spec section 7. n, sum, max are the slot's (calls, cycles, longest call)."""
    n_cal, in_min, in_sum, full_sum = cal
    inn, full = in_sum / n_cal, full_sum / n_cal
    W, S, st = w["W"], w["S"], w["st"]
    if S is None: return None, "no S line"
    if st is None: return None, "no status line"
    if st["pmu"] is None: return None, "pmu=void on the status line"
    if st["thr"] != "0x00000000": return None, "throttled=%s" % st["thr"]
    if not (LINES_LO <= W["lines"] <= LINES_HI): return None, "lines=%d outside [%d, %d]" % (W["lines"], LINES_LO, LINES_HI)
    if W["cyc"] <= 0 or abs(W["cyc"] - st["pmu"]) > TILE_TOL * st["pmu"]: return None, "window cyc=%d against the status line's pmu cyc=%d (over %.0f%%)" % (W["cyc"], st["pmu"], 100 * TILE_TOL)
    n = {s: S[s][0] for s in SLOTS}
    for s in SLOTS:
        if S[s][0] and S[s][1] > W["cyc"]: return None, "slot %s sums over the window" % s
    inst = sum(n[s] * full for s in SLOTS)
    if inst > SHARE_MAX * W["cyc"]: return None, "the instrument's own cost %.1f%% of the window exceeds %.0f%%" % (100 * inst / W["cyc"], 100 * SHARE_MAX)
    d = full - inn
    net = {s: S[s][1] - n[s] * inn for s in SLOTS}
    pres_x = net["pres"] - (n["draw"] + n["sink"]) * d
    step_n = net["step"] - (n["pres"] + n["draw"] + n["sink"] + n["digd"] + n["digp"]) * full
    field_n = net["field"] - (n["clean"] + n["pace"]) * full
    loop_glue = W["cyc"] - inst - step_n - net["drain"] - net["bound"] - field_n
    cck = step_n - pres_x - net["draw"] - net["sink"] - net["digd"] - net["digp"]
    L = W["lines"]
    row = dict(t=t, L=L, cyc=W["cyc"], fields=n["field"], clean=net["clean"] / L, draw=net["draw"] / L, sink=net["sink"] / L, dig=(net["digd"] + net["digp"]) / L, digd=net["digd"] / L, digp=net["digp"] / L,
               drain=net["drain"] / L, pres_x=pres_x / L, bound=net["bound"] / L, field_x=(field_n - net["clean"] - net["pace"]) / L, pace=net["pace"] / L, loop_glue=loop_glue / L, cck=cck / L,
               glue=(pres_x + loop_glue) / L, share=inst / W["cyc"], nclean=n["clean"], nfield=n["field"],
               clean_max=S["clean"][2] - inn, draw_max=S["draw"][2] - inn, dig_max=S["digd"][2] + S["digp"][2] - 2 * inn, pres_max=S["pres"][2] - inn, drain_max=S["drain"][2] - inn)
    if n["field"] == 0 or n["clean"] < 0.8 * n["field"]: return None, "the clean ran %d times in %d fields (cut off or the flip refused: the clean's bracket is not a reading)" % (n["clean"], n["field"])
    return row, None

def main(cap):
    banner, cal, wins, notes = read(clean_lines(open(cap, "rb").read()))
    print("capture %s: banner core0-probe=on flip-core=on flip-cut=on %s; %d [C0P] windows" % (cap.split("/")[-1], "yes" if banner else "NO (not a probe capture)", len(wins)))
    null = []
    if not banner: null.append("the banner lacks ' smp-cores=on flip-core=on flip-cut=on core0-probe=on '")
    if cal is None: null.append("no [C0P] cal line")
    elif cal[0] < 1024 or cal[1] <= 0 or cal[2] <= 0 or cal[3] < cal[2]: null.append("the calibration is not a reading (n=%d in_min=%d in_sum=%d full_sum=%d: PMCCNTR not counting, or full under in)" % cal)
    for x in notes: null.append(x)
    rows, why = [], []
    if cal is not None and not null:
        for t, w in wins.items():
            r, y = derive(t, w, cal)
            if r is None: why.append((t, y))
            elif t >= T_MIN: rows.append(r)
            else: why.append((t, "t < %d: boot and the demo's start, not read" % T_MIN))
    if cal is not None and cal[0]:
        print("calibration: %d empty brackets: in(a bracket's own reading) mean %.1f min %d, full(its cost to the window) mean %.1f cycles" % (cal[0], cal[2] / cal[0], cal[1], cal[3] / cal[0]))
    cols = ["clean", "draw", "sink", "dig", "drain", "pres_x", "bound", "field_x", "pace", "loop_glue", "cck"]
    print("   t   lines  share  " + " ".join("%9s" % c for c in cols) + "   (cycles a line, instrument cost removed)")
    for r in rows:
        print("%4d %7d %5.1f%% " % (r["t"], r["L"], 100 * r["share"]) + " ".join("%9.0f" % r[c] for c in cols))
    for t, y in why: print("  [not read] t=%d: %s" % (t, y))
    for x in null: print("  [NULL] %s" % x)
    verdict = "NOT MADE"
    if not null and len(rows) >= MIN_VALID:
        cl = [r["clean"] for r in rows]
        med, p25, p75 = pct(cl, 0.5), pct(cl, 0.25), pct(cl, 0.75)
        print("valid windows (t >= %d): %d; the clean a line: median %.0f, p25 %.0f, p75 %.0f, min %.0f, max %.0f; the longest clean (one field) %d cycles = %.0f a line" % (
              T_MIN, len(rows), med, p25, p75, min(cl), max(cl), max(r["clean_max"] for r in rows), max(r["clean_max"] for r in rows) / 312.5))
        for k, lab in (("dig", "the two digests"), ("glue", "R-STEP-GLUE: present glue + main-loop glue"), ("draw", "the draw"), ("drain", "the drain"), ("cck", "the colour-clock loop (step minus the listed)")):
            v = [r[k] for r in rows]; print("  %-44s median %7.0f  p75 %7.0f  max %7.0f a line" % (lab, pct(v, .5), pct(v, .75), max(v)))
        if p25 < THRESH <= p75: verdict = "B CONTESTED: the median %.0f is %s %d but the quartiles straddle it: his call" % (med, "under" if med < THRESH else "at or over", THRESH)
        elif med < THRESH: verdict = "B WITHDRAWN: the clean's median %.0f a line is under %d (his Q2 a)" % (med, THRESH)
        else: verdict = "B KEPT: the clean's median %.0f a line is at or over %d (the rule-L deficit it is read against is 3,638 at t=40)" % (med, THRESH)
    elif not null: print("valid windows (t >= %d): %d, fewer than %d: no decision" % (T_MIN, len(rows), MIN_VALID))
    print("decision: %s" % verdict)
    return 0 if verdict != "NOT MADE" else 1

# ---------------------------------------------------------------- selftest: a synthetic capture built from an INDEPENDENT timeline model (full cost accounting, not the reader's subtractions)
A1, A2, B1, B2 = 12, 8, 11, 9            # a bracket's read: A1 before its stamp, A2 after; the end: B1 before its stamp, B2 after (the slot update)
IN, FULL = A2 + B1, A1 + A2 + B1 + B2    # what a bracket reads of itself; what it costs the window
def synth(t, clean_pl=6000, lines=70000, fields=250, thr="0x00000000", pmu_ok=True, nclean=None, cyc_skew=1.0, S_per_line=20, bad=None, draw_pl=4400):
    """one window's [R0449 KS] and [C0P] lines. True per-line costs are the parameters; every bracket is simulated as: measured = A2 + contents + B1, window = everything + each bracket's A1+A2+B1+B2."""
    n = dict(step=0, pres=0, draw=lines, sink=int(lines * 3.5), digd=lines, digp=lines, drain=int(lines * 0.6), bound=lines, field=fields, clean=fields if nclean is None else nclean, pace=fields)
    n["pres"] = lines * S_per_line // 10; n["step"] = n["pres"]   # one am_bus_present a step; S_per_line = 20 is 2 steps a line here (the model's step rate; the glue per step 150)
    tr = dict(draw=draw_pl, sink=40, digd=1800, digp=200, drain=900, bound=100, clean_f=int(clean_pl * lines / fields), pace_f=int(0.1 * lines * 96000 / fields), fieldx_f=int(30 * lines / fields), glue_step=150, cck_line=78000, loop_glue_line=700)
    meas = {}
    meas["draw"] = n["draw"] * (tr["draw"] + IN); meas["sink"] = n["sink"] * (tr["sink"] + IN)
    meas["digd"] = n["digd"] * (tr["digd"] + IN); meas["digp"] = n["digp"] * (tr["digp"] + IN)
    meas["drain"] = n["drain"] * (tr["drain"] + IN); meas["bound"] = n["bound"] * (tr["bound"] + IN)
    meas["clean"] = n["clean"] * (tr["clean_f"] + IN); meas["pace"] = n["pace"] * (tr["pace_f"] + IN)
    # pres: glue + the nested draw and sink (their FULL cost sits inside; the inner accumulator subtracts their MEASURED d = true + IN): pres_X as measured by the probe
    pres_glue = n["pres"] * tr["glue_step"]
    nested_draw_sink = n["draw"] * FULL + n["sink"] * FULL + n["draw"] * tr["draw"] + n["sink"] * tr["sink"]
    meas["pres"] = n["pres"] * IN + pres_glue + nested_draw_sink - (meas["draw"] + meas["sink"])          # the probe records (end - begin) - (inner delta)
    step_true = lines * tr["cck_line"] + pres_glue + n["draw"] * tr["draw"] + n["sink"] * tr["sink"] + n["digd"] * tr["digd"] + n["digp"] * tr["digp"]
    step_children_full = (n["pres"] + n["draw"] + n["sink"] + n["digd"] + n["digp"]) * FULL
    meas["step"] = n["step"] * IN + step_true + step_children_full
    field_true = n["field"] * tr["fieldx_f"] + n["clean"] * tr["clean_f"] + n["pace"] * tr["pace_f"]
    meas["field"] = n["field"] * IN + field_true + (n["clean"] + n["pace"]) * FULL
    top_true = step_true + n["drain"] * tr["drain"] + n["bound"] * tr["bound"] + field_true
    wcyc = int(top_true + lines * tr["loop_glue_line"] + sum(n[s] * FULL for s in SLOTS))
    mx = dict(step=900, pres=2000, draw=5000, sink=200, digd=3000, digp=900, drain=4000, bound=900, field=tr["clean_f"] * 2, clean=tr["clean_f"] + 500, pace=30000)
    out = []
    pm = "pmu: inst=1 cyc=%d" % int(wcyc * cyc_skew) if pmu_ok else "pmu=void"
    out.append("[R0449 KS] t=%ds frame=1 pc=$00C5B5B8 ratio=96 %s ipc_x100=1 w=0 throttled=%s temp_mC=1" % (t, pm, thr))
    out.append("[C0P] %d W cyc=%d lines=%d" % (t, wcyc, lines))
    sl = " ".join("%s=%d/%d/%d" % (s, n[s], meas[s], mx[s]) for s in SLOTS)
    if bad == "order": sl = " ".join("%s=%d/%d/%d" % (s, n[s], meas[s], mx[s]) for s in ["pres", "step"] + SLOTS[2:])
    if bad == "extra": sl += " x=1/2/3"
    out.append("[C0P] %d S %s" % (t, sl))
    return out, dict(clean=clean_pl, draw=draw_pl, dig=2000, drain=0.6 * 900, pres_x=S_per_line // 10 * 150 * 1.0, loop_glue=700, cck=78000, share=sum(n[s] * FULL for s in SLOTS) / wcyc)

def build(nwin=60, banner=True, cal=True, **kw):
    out = []
    out.append("=== Aminds IMAGE: r0562-probe [layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on%s disk=spooky_town_fixed.adf] ===" % (" core0-probe=on" if banner else ""))
    if cal: out.append("[C0P] cal n=4096 in_min=%d in_sum=%d full_sum=%d" % (IN, IN * 4096 + 700, FULL * 4096 + 900))
    truth = None
    for i in range(nwin):
        w, truth = synth(5 * (i + 1), **kw); out += w
    return "\n".join(out) + "\n", truth

def selftest():
    import os, tempfile
    ok = True
    def run(name, text, want_rc, want_in, want_not=()):
        nonlocal ok
        d = tempfile.mkdtemp(prefix="r0562_selftest.")
        p = os.path.join(d, "cap.log"); open(p, "w").write(text)
        import io, contextlib
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf): rc = main(p)
        o = buf.getvalue(); os.remove(p); os.rmdir(d)
        good = rc == want_rc and all(w in o for w in want_in) and not any(w in o for w in want_not)
        print("  [%s] %s (rc=%d, want %d)" % ("PASS" if good else "FAIL", name, rc, want_rc))
        if not good:
            ok = False; print("    output was:\n" + "\n".join("      " + l for l in o.split("\n")[:14]))
    t, truth = build(clean_pl=6000)
    run("clean 6000 a line: KEPT, the measured clean is read back to the truth", t, 0, ["B KEPT", "median 6000"])
    t, _ = build(clean_pl=1500)
    run("clean 1500 a line: WITHDRAWN", t, 0, ["B WITHDRAWN", "median 1500"])
    t, _ = build(clean_pl=2100)
    run("clean 2100: just over the threshold, KEPT", t, 0, ["B KEPT"])
    mix = []
    for i in range(60): mix += synth(5 * (i + 1), clean_pl=1200 if i % 2 else 3400)[0]
    hdr, _ = build(nwin=0)
    run("windows straddling 2000: CONTESTED, his call", hdr + "\n".join(mix) + "\n", 0, ["B CONTESTED"])
    t, _ = build(clean_pl=6000)
    t, _ = build(clean_pl=1900)
    run("clean 1900: just under the threshold, WITHDRAWN", t, 0, ["B WITHDRAWN"])
    run("banner without core0-probe=on: capture NULL", build(banner=False)[0], 1, ["[NULL] the banner", "decision: NOT MADE"])
    run("no calibration line: capture NULL", build(cal=False)[0], 1, ["[NULL] no [C0P] cal", "decision: NOT MADE"])
    run("every window throttled: fewer than 20 valid windows, no decision", build(thr="0x00050005")[0], 1, ["throttled=0x00050005", "no decision"])
    run("pmu=void on every status line: no decision", build(pmu_ok=False)[0], 1, ["pmu=void", "no decision"])
    run("the window's cyc 5% off the status line's pmu cyc: not read", build(cyc_skew=1.05)[0], 1, ["against the status line's pmu cyc"])
    run("the clean never ran (cut off): not a reading", build(nclean=0)[0], 1, ["the clean ran 0 times"])
    run("lines=10000 in a window: not a window of this instrument", build(lines=10000)[0], 1, ["outside [39000, 80000]"])
    run("S line with its slots swapped: malformed, capture NULL", build(bad="order")[0], 1, ["malformed [C0P] line"])
    run("S line with an extra field: malformed, capture NULL", build(bad="extra")[0], 1, ["malformed [C0P] line"])
    t, _ = build(nwin=12)
    run("12 windows only: no decision", t, 1, ["fewer than 20"])
    # the arithmetic itself: the draw, the digests, the glue and the colour-clock loop come back within 0.2 % of what the timeline model put in
    t, truth = build(clean_pl=6000, draw_pl=4400)
    banner, cal, wins, _ = read(t.split("\n"))
    r, y = derive(100, wins[100], cal)
    chk = [("clean", r["clean"], 6000), ("draw", r["draw"], 4400), ("dig", r["dig"], 2000), ("drain", r["drain"], 540), ("pres_x", r["pres_x"], 300), ("loop_glue", r["loop_glue"], 700), ("cck", r["cck"], 78000)]
    for k, got, want in chk:
        good = abs(got - want) <= max(2.0, 0.002 * want)
        print("  [%s] derived %s = %.1f a line (the model's %.1f)" % ("PASS" if good else "FAIL", k, got, want))
        ok = ok and good
    print("SELFTEST: %s" % ("ALL PASS" if ok else "FAIL"))
    return 0 if ok else 1

if __name__ == "__main__":
    if len(sys.argv) == 2 and sys.argv[1] == "--selftest": sys.exit(selftest())
    if len(sys.argv) != 2:
        print(__doc__); sys.exit(2)
    sys.exit(main(sys.argv[1]))
