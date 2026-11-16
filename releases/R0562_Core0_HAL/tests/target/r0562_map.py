#!/usr/bin/env python3
"""R0562 (Q2 a, "R0562: Q1 a; Q2 a; Q3 a", Francesco 2026-11-15; ADR-0085 Amendment A4, RATIFIED 2026-11-15: THE READER OF THE CORE-0 PROBE IMAGE (AMINDS_CORE0_PROBE; specs/core0_probe.md, which this file implements
section by section: the grammar is its section 5, the nulls section 8, the arithmetic section 7, the decision section 8). Revision 2 (after Gate 2 attempt 1, docs/gate2i_review_1.md): nine slots (the digests are not
bracketed), the clean nested in `bound` (the publication in ks_boundary), a garbled [C0P] line voids only its window, the pre-declared clean-only fallback when N6 voids windows, the CONTESTED band restricted to
medians near 2,000, a late-attached UART reads the table without a decision, and `pres_inline` printed per window.
It reads, per 5 s window, the [C0P] lines (PMCCNTR_EL0 cycles of core 0's brackets, printed after the window's [R0449 KS] line) and the status line's own pmu cyc=, throttled= and pres_inline=,
and prints, per valid window and in cycles a line: the clean, the draw, Paula's sink, the drain, the present glue (am_bus_present exclusive of its sinks), the boundary callback's other work, the field's other work,
the pace-wait, the main loop's glue (the residual), the colour-clock loop (the step minus what is listed) and the work total against S1's O_P at the same t. Then the decision of the release:
B (the clean on core 2) is WITHDRAWN iff the median over the valid windows of the clean's cycles a line is under 2,000 (his Q2 a: "se risulta sotto 2 mila a riga, lo ritiro").
Usage: r0562_map.py [--clean-in bound|field] <capture> | --selftest      exit 0 iff the capture is a probe capture with a decision made (selftest: iff every synthetic case reads as declared)
"""
import re, sys

# ---- the one number that is his (his Q2 a) ----
THRESH = 2000              # cycles a line: the clean under this withdraws B
# ---- every other threshold is a PROPOSAL of this specification (ADR-0085 A4 asks him to ratify them; specs/core0_probe.md section 8) ----
MIN_VALID = 20             # valid windows (t >= T_MIN) needed for a decision
T_MIN = 30                 # seconds: the first windows hold boot, the loading of the diskette and the demo's start (R0537's own rule for its captures)
LINES_LO, LINES_HI = 39000, 80000        # a 5 s PAL window is 78,125 lines at ratio 100 (15,625 a second); a window outside is not a window of this instrument
TILE_TOL = 0.02            # the probe's window against the status line's pmu cyc= (the same counter, tiling windows)
SHARE_MAX = 0.10           # the instrument's own cost (sum of n x full) over the window's cycles: above it the window is perturbed (N6)
BAND = 0.10                # CONTESTED only when the median is within this fraction of THRESH and the quartiles straddle it
GARBLED_MAX = 3            # [C0P] lines that do not parse: each voids its window; more than this and the capture is null
WORK_BAND = 0.05           # the work total against S1's O_P at the same t: outside it the figures other than the clean are read as suspect (the clean is bracketed by itself)
SLOTS = ["step", "pres", "draw", "sink", "drain", "bound", "field", "clean", "pace"]   # the order of the S line (spec section 5)
# S1's O_P at the same t (cycles a line), releases/R0558_Spooky_Core0/tests/target/sitting_2026-11-15/s1_map_reading.txt, column O_P [read]; the K all-P image
S1_OP = {5: 61197, 10: 82768, 15: 83149, 20: 81592, 25: 83242, 30: 90445, 35: 98841, 40: 100088, 45: 91151, 50: 82109, 55: 83124, 60: 82973, 65: 88647, 70: 83487, 75: 78607, 80: 78312, 85: 85137, 90: 83861,
         95: 83941, 100: 83358, 105: 83214, 110: 83458, 115: 85681, 120: 93333, 125: 82339, 130: 83063, 135: 83416, 140: 85157, 145: 80164, 150: 80760, 155: 82066, 160: 85124, 165: 87636, 170: 81981,
         175: 82339, 180: 87493, 185: 83935, 190: 84513, 195: 84459, 200: 82040, 205: 82121, 210: 78138, 215: 81142, 220: 91261, 225: 87604, 230: 85150, 235: 86949, 240: 85830, 245: 87110, 250: 89136,
         255: 86681, 260: 86747, 265: 84791, 270: 84241, 275: 84126, 280: 84259, 285: 83252, 290: 84421, 295: 84304, 300: 97414, 305: 97446, 310: 97000, 315: 97423, 320: 97382, 325: 97371, 330: 97207,
         335: 97259, 340: 97378, 345: 96969, 350: 91270, 355: 85143, 360: 85153, 365: 85045, 370: 69304, 375: 61342, 380: 61364, 385: 61294}
CAL = re.compile(r"^\[C0P\] cal n=(\d+) in_min=(\d+) in_sum=(\d+) full_sum=(\d+)$")
WL = re.compile(r"^\[C0P\] (\d+) W cyc=(\d+) lines=(\d+)$")
SL = re.compile(r"^\[C0P\] (\d+) S " + " ".join(r"%s=(\d+)/(\d+)/(\d+)" % s for s in SLOTS) + r"$")
ST = re.compile(r"^\[R0449 KS\] t=(\d+)s .*?(pmu: inst=\d+ cyc=(\d+)|pmu=void) .*throttled=(0x[0-9A-Fa-f]+)")
INL = re.compile(r" pres_inline=(\d+)")
TLAB = re.compile(r"^\[C0P\] (\d+) ")
BANNER = re.compile(r"^=== Aminds IMAGE: .*\[.* smp-cores=on flip-core=on flip-cut=on core0-probe=on .*\] ===")

def clean_lines(raw):
    return raw.replace(b"\0", b"").replace(b"\r", b"").decode("latin-1").split("\n")

def pct(xs, q):
    xs = sorted(xs)
    return xs[min(len(xs) - 1, int(q * len(xs)))]

def read(lines):
    """-> (banner_ok, cal, windows, notes). windows: dict t -> dict(W, S, st, bad). A malformed [C0P] line is a note; if it carries a t, that window is marked bad (void), else the capture's garbled count still counts it."""
    banner = any(BANNER.match(l) for l in lines)
    cal, W, S, st, notes, bad = None, {}, {}, {}, [], {}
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
            notes.append("malformed [C0P] line: %s" % l[:100])
            m = TLAB.match(l)
            if m and not l.startswith("[C0P] cal"): bad[int(m.group(1))] = True
            continue
        m = ST.match(l)
        if m:
            mi = INL.search(l)
            st[int(m.group(1))] = dict(pmu=None if m.group(3) is None else int(m.group(3)), thr=m.group(4), inl=None if mi is None else int(mi.group(1)))
    prev = 0
    for t in sorted(st):            # pres_inline is cumulative since boot: the window's own count is the difference
        v = st[t]["inl"]
        st[t]["inl_d"] = None if v is None else v - prev
        if v is not None: prev = v
    wins = {}
    for t in sorted(set(W) | set(S) | set(bad)):
        wins[t] = dict(W=W.get(t), S=S.get(t), st=st.get(t), bad=t in bad)
    return banner, cal, wins, notes

def derive(t, w, cal, clean_in="bound"):
    """one window -> (row or None, reason). The arithmetic of spec section 7. n, sum, max are the slot's (calls, cycles, longest call). A window over N6 is returned as a row with row["n6"] = True
    (only its clean figure is usable: the pre-declared clean-only fallback, spec section 8). `clean_in` is where the clean's bracket nests: "bound" on the shipped path (ks_boundary's publication), "field" if the field hook publishes."""
    n_cal, in_min, in_sum, full_sum = cal
    inn, full = in_sum / n_cal, full_sum / n_cal
    W, S, st = w["W"], w["S"], w["st"]
    if w.get("bad"): return None, "a [C0P] line of this window is garbled"
    if W is None: return None, "no W line"
    if S is None: return None, "no S line"
    if st is None: return None, "no status line"
    if st["pmu"] is None: return None, "pmu=void on the status line"
    if st["thr"] != "0x00000000": return None, "throttled=%s" % st["thr"]
    if not (LINES_LO <= W["lines"] <= LINES_HI): return None, "lines=%d outside [%d, %d]" % (W["lines"], LINES_LO, LINES_HI)
    if W["cyc"] <= 0 or abs(W["cyc"] - st["pmu"]) > TILE_TOL * st["pmu"]: return None, "window cyc=%d against the status line's pmu cyc=%d (over %.0f%%)" % (W["cyc"], st["pmu"], 100 * TILE_TOL)
    n = {s: S[s][0] for s in SLOTS}
    for s in SLOTS:
        if S[s][0] and S[s][1] > W["cyc"]: return None, "slot %s sums over the window" % s
    if n["field"] == 0 or n["clean"] < 0.8 * n["field"]: return None, "the clean ran %d times in %d fields (cut off or the flip refused: the clean's bracket is not a reading)" % (n["clean"], n["field"])
    inst = sum(n[s] * full for s in SLOTS)
    d = full - inn
    net = {s: S[s][1] - n[s] * inn for s in SLOTS}
    in_b = clean_in == "bound"
    pres_x = net["pres"] - (n["draw"] + n["sink"]) * d
    step_n = net["step"] - (n["pres"] + n["draw"] + n["sink"]) * full
    bound_n = net["bound"] - (n["clean"] * full if in_b else 0)
    field_n = net["field"] - (n["pace"] + (0 if in_b else n["clean"])) * full
    loop_glue = W["cyc"] - inst - step_n - net["drain"] - bound_n - field_n
    cck = step_n - pres_x - net["draw"] - net["sink"]
    L = W["lines"]
    bound_x = (bound_n - (net["clean"] if in_b else 0)) / L
    field_x = (field_n - net["pace"] - (0 if in_b else net["clean"])) / L
    work = (W["cyc"] - inst - net["pace"]) / L
    o_p = S1_OP.get(t)
    row = dict(t=t, L=L, cyc=W["cyc"], fields=n["field"], clean=net["clean"] / L, draw=net["draw"] / L, sink=net["sink"] / L, drain=net["drain"] / L, pres_x=pres_x / L, bound_x=bound_x, field_x=field_x,
               bf_x=bound_x + field_x, pace=net["pace"] / L, loop_glue=loop_glue / L, cck=cck / L, glue=(pres_x / L + loop_glue / L), work=work, vs_s1=None if o_p is None else work / o_p - 1.0,
               share=inst / W["cyc"], nclean=n["clean"], nfield=n["field"], inl=st.get("inl_d"), n6=False,
               clean_max=S["clean"][2] - inn, draw_max=S["draw"][2] - inn, pres_max=S["pres"][2] - inn, drain_max=S["drain"][2] - inn)
    if inst > SHARE_MAX * W["cyc"]:
        row["n6"] = True
        return row, "the instrument's own cost %.1f%% of the window exceeds %.0f%% (N6)" % (100 * inst / W["cyc"], 100 * SHARE_MAX)
    return row, None

def decide(cl):
    """the decision rule on a list of per-window mean cleans (cycles a line) -> (verdict text, stats text)"""
    med, p25, p75 = pct(cl, 0.5), pct(cl, 0.25), pct(cl, 0.75)
    straddle = p25 < THRESH <= p75
    near = abs(med - THRESH) <= BAND * THRESH
    side = "under" if med < THRESH else "at or over"
    if straddle and near: v = "B CONTESTED: the median %.0f is %s %d and within %.0f%% of it, and the quartiles straddle it: his call" % (med, side, THRESH, 100 * BAND)
    elif med < THRESH: v = "B WITHDRAWN: the clean's median %.0f a line is under %d (his Q2 a)" % (med, THRESH)
    else: v = "B KEPT: the clean's median %.0f a line is at or over %d (the rule-L deficit it is read against is 3,638 at t=40)" % (med, THRESH)
    if straddle and not near: v += " [the quartiles straddle %d but the median is %.0f%% from it: the median decides, the spread is printed]" % (THRESH, 100 * abs(med - THRESH) / THRESH)
    return v, (med, p25, p75)

def main(cap, clean_in="bound"):
    banner, cal, wins, notes = read(clean_lines(open(cap, "rb").read()))
    print("capture %s: banner core0-probe=on flip-core=on flip-cut=on %s; %d [C0P] windows; the clean is taken to nest in `%s`" % (cap.split("/")[-1], "yes" if banner else "NO (not seen)", len(wins), clean_in))
    null, soft = [], []
    if not banner: soft.append("the banner lacks ' smp-cores=on flip-core=on flip-cut=on core0-probe=on ' (a UART attached after the boot, or not a probe image): the table below is NOT DECISIVE")
    if cal is None: null.append("no [C0P] cal line")
    elif cal[0] < 1024 or cal[1] <= 0 or cal[2] <= 0 or cal[3] < cal[2]: null.append("the calibration is not a reading (n=%d in_min=%d in_sum=%d full_sum=%d: PMCCNTR not counting, or full under in)" % cal)
    if len(notes) > GARBLED_MAX: null.append("%d [C0P] lines do not parse (more than %d): the capture is null" % (len(notes), GARBLED_MAX))
    for x in notes: print("  [garbled] %s" % x)
    rows, rows6, why = [], [], []
    if cal is not None and not null:
        for t, w in wins.items():
            r, y = derive(t, w, cal, clean_in)
            if r is None: why.append((t, y))
            elif t < T_MIN: why.append((t, "t < %d: boot and the demo's start, not read" % T_MIN))
            elif r["n6"]: rows6.append(r); why.append((t, y + "; its clean figure is kept for the clean-only fallback"))
            else: rows.append(r)
    if cal is not None and cal[0]:
        print("calibration: %d empty brackets: in(a bracket's own reading) mean %.1f min %d, full(its cost to the window) mean %.1f cycles" % (cal[0], cal[2] / cal[0], cal[1], cal[3] / cal[0]))
    cols = ["clean", "draw", "sink", "drain", "pres_x", "bound_x", "field_x", "pace", "loop_glue", "cck", "work"]
    print("   t   lines  share  inl " + " ".join("%9s" % c for c in cols) + "  vsS1   (cycles a line, instrument cost removed; inl = inline am_bus_present drains in the window)")
    for r in rows:
        print("%4d %7d %5.1f%% %4s " % (r["t"], r["L"], 100 * r["share"], "-" if r["inl"] is None else r["inl"]) + " ".join("%9.0f" % r[c] for c in cols) + ("   n/a" if r["vs_s1"] is None else " %+5.1f%%" % (100 * r["vs_s1"])))
    for t, y in why: print("  [not read] t=%d: %s" % (t, y))
    for x in null: print("  [NULL] %s" % x)
    for x in soft: print("  [NOT DECISIVE] %s" % x)
    verdict = "NOT MADE"
    if not null and len(rows) >= MIN_VALID:
        cl = [r["clean"] for r in rows]
        v, (med, p25, p75) = decide(cl)
        print("valid windows (t >= %d): %d; the clean a line: median %.0f, p25 %.0f, p75 %.0f, min %.0f, max %.0f; the longest clean (one field) %d cycles = %.0f a line" % (
              T_MIN, len(rows), med, p25, p75, min(cl), max(cl), max(r["clean_max"] for r in rows), max(r["clean_max"] for r in rows) / 312.5))
        for k, lab in (("glue", "R-STEP-GLUE: present glue + main-loop glue"), ("draw", "the draw"), ("drain", "the drain"), ("cck", "the colour-clock loop (step minus the listed; the digests are in it)"),
                       ("bf_x", "bound + field other work (placement-independent)"), ("work", "work total (everything but the pace-wait)")):
            xs = [r[k] for r in rows]; print("  %-62s median %7.0f  p75 %7.0f  max %7.0f a line" % (lab, pct(xs, .5), pct(xs, .75), max(xs)))
        inl = [r["inl"] for r in rows if r["inl"] is not None]
        if inl: print("  inline am_bus_present drains a window (unbracketed; their draws and sinks still count in n_draw and n_sink, so pres_x is understated by about d per such call and their time lands in cck): median %d, max %d, total %d" % (pct(inl, .5), max(inl), sum(inl)))
        bx = pct([r["bound_x"] for r in rows], .5); fx = pct([r["field_x"] for r in rows], .5)
        if min(bx, fx) < -0.5 * med:
            print("  [PLACEMENT] the median bound_x %.0f or field_x %.0f is negative by about the clean: the clean's bracket nests in the OTHER hook than `%s`; rerun with --clean-in %s. bf_x (their sum) and the clean itself do not depend on it." % (bx, fx, clean_in, "field" if clean_in == "bound" else "bound"))
        vs = [abs(r["vs_s1"]) for r in rows if r["vs_s1"] is not None]
        if vs:
            out = sum(1 for x in vs if x > WORK_BAND)
            print("  cross-check: the work total is within %.0f%% of S1's O_P at the same t in %d of %d windows (median |dev| %.1f%%)%s" % (100 * WORK_BAND, len(vs) - out, len(vs), 100 * pct(vs, .5),
                  "" if pct(vs, .5) <= WORK_BAND else "; OUTSIDE THE BAND: the figures other than the clean are read as suspect (a bracket or the layout), the clean decision is not changed by it"))
        verdict = v
        if rows6: print("  (%d further windows were voided by N6 only; their clean figures are not in the median above)" % len(rows6))
        if soft: verdict = "NOT MADE: the banner is not in the capture (a UART attached late, or not a probe image); provisional reading, NOT DECISIVE: " + v
    elif not null and len(rows) + len(rows6) >= MIN_VALID and not soft:
        cl = [r["clean"] for r in rows + rows6]
        v, (med, p25, p75) = decide(cl)
        print("CLEAN-ONLY FALLBACK (pre-declared, spec section 8): %d windows pass every null but N6 (the instrument's cost over %.0f%% of the window, mostly `pres` at one bracket a step) and %d are fully valid;" % (len(rows6), 100 * SHARE_MAX, len(rows)))
        print("  the clean is bracketed once a field (a perturbation of about 100 cycles in about 600,000), so its figure is read over all %d windows; every other column is NOT read. The clean a line: median %.0f, p25 %.0f, p75 %.0f, min %.0f, max %.0f" % (
              len(cl), med, p25, p75, min(cl), max(cl)))
        verdict = v + " [clean-only fallback: his call on whether the perturbation is negligible]"
    elif not null:
        print("valid windows (t >= %d): %d (+%d N6-only), fewer than %d: no decision" % (T_MIN, len(rows), len(rows6), MIN_VALID))
        if soft and len(rows) + len(rows6): print("  (and the banner is not in the capture)")
    print("decision: %s" % verdict)
    return 0 if not verdict.startswith("NOT MADE") else 1

# ---------------------------------------------------------------- selftest: a synthetic capture built from an INDEPENDENT timeline model (full cost accounting, not the reader's subtractions)
A1, A2, B1, B2 = 12, 8, 11, 9            # a bracket's read: A1 before its stamp, A2 after; the end: B1 before its stamp, B2 after (the slot update)
IN, FULL = A2 + B1, A1 + A2 + B1 + B2    # what a bracket reads of itself; what it costs the window
def synth(t, clean_pl=6000, lines=70000, fields=250, thr="0x00000000", pmu_ok=True, nclean=None, cyc_skew=1.0, S_per_line=20, bad=None, draw_pl=4400, clean_in="bound", inl=0):
    """one window's [R0449 KS] and [C0P] lines. True per-line costs are the parameters; every bracket is simulated as: measured = A2 + contents + B1, window = everything + each bracket's A1+A2+B1+B2.
    `clean_in` is where the MODEL puts the clean's bracket (the parent hook whose measured time contains it): "bound" is the shipped path, "field" the other."""
    n = dict(step=0, pres=0, draw=lines, sink=int(lines * 3.5), drain=int(lines * 0.6), bound=lines, field=fields, clean=fields if nclean is None else nclean, pace=fields)
    n["pres"] = lines * S_per_line // 10; n["step"] = n["pres"]   # one am_bus_present a step; S_per_line = 20 is 2 steps a line here (the model's step rate; the glue per step 150)
    tr = dict(draw=draw_pl, sink=40, drain=900, bound=100, clean_f=int(clean_pl * lines / fields), pace_f=int(0.1 * lines * 96000 / fields), fieldx_f=int(30 * lines / fields), glue_step=150, cck_line=78000, loop_glue_line=700)
    meas = {}
    meas["draw"] = n["draw"] * (tr["draw"] + IN); meas["sink"] = n["sink"] * (tr["sink"] + IN)
    meas["drain"] = n["drain"] * (tr["drain"] + IN)
    meas["clean"] = n["clean"] * (tr["clean_f"] + IN); meas["pace"] = n["pace"] * (tr["pace_f"] + IN)
    # pres: glue + the nested draw and sink (their FULL cost sits inside; the inner accumulator subtracts their MEASURED d = true + IN): pres_X as measured by the probe
    pres_glue = n["pres"] * tr["glue_step"]
    nested_draw_sink = n["draw"] * FULL + n["sink"] * FULL + n["draw"] * tr["draw"] + n["sink"] * tr["sink"]
    meas["pres"] = n["pres"] * IN + pres_glue + nested_draw_sink - (meas["draw"] + meas["sink"])          # the probe records (end - begin) - (inner delta)
    step_true = lines * tr["cck_line"] + pres_glue + n["draw"] * tr["draw"] + n["sink"] * tr["sink"]
    step_children_full = (n["pres"] + n["draw"] + n["sink"]) * FULL
    meas["step"] = n["step"] * IN + step_true + step_children_full
    clean_true, clean_full = n["clean"] * tr["clean_f"], n["clean"] * FULL
    meas["bound"] = n["bound"] * (tr["bound"] + IN) + ((clean_true + clean_full) if clean_in == "bound" else 0)
    meas["field"] = n["field"] * (tr["fieldx_f"] + IN) + n["pace"] * (tr["pace_f"] + FULL) + ((clean_true + clean_full) if clean_in == "field" else 0)
    top_true = step_true + n["drain"] * tr["drain"] + n["bound"] * tr["bound"] + n["field"] * tr["fieldx_f"] + clean_true + n["pace"] * tr["pace_f"]
    wcyc = int(top_true + lines * tr["loop_glue_line"] + sum(n[s] * FULL for s in SLOTS))
    mx = dict(step=900, pres=2000, draw=5000, sink=200, drain=4000, bound=900, field=tr["clean_f"] * 2, clean=tr["clean_f"] + 500, pace=30000)
    out = []
    pm = "pmu: inst=1 cyc=%d" % int(wcyc * cyc_skew) if pmu_ok else "pmu=void"
    out.append("[R0449 KS] t=%ds frame=1 pc=$00C5B5B8 ratio=96 %s ipc_x100=1 w=0 tx_max_fill=1 pres_inline=%d pres_peak=1/1 throttled=%s temp_mC=1" % (t, pm, inl * (t // 5), thr))
    out.append("[C0P] %d W cyc=%d lines=%d" % (t, wcyc, lines))
    sl = " ".join("%s=%d/%d/%d" % (s, n[s], meas[s], mx[s]) for s in SLOTS)
    if bad == "order": sl = " ".join("%s=%d/%d/%d" % (s, n[s], meas[s], mx[s]) for s in ["pres", "step"] + SLOTS[2:])
    if bad == "extra": sl += " x=1/2/3"
    out.append("[C0P] %d S %s" % (t, sl))
    return out, dict(clean=clean_pl, draw=draw_pl, drain=0.6 * 900, pres_x=S_per_line // 10 * 150 * 1.0, loop_glue=700, cck=78000, bound_x=100.0, field_x=30.0,
                     share=sum(n[s] * FULL for s in SLOTS) / wcyc)

def build(nwin=60, banner=True, cal=True, garble=(), **kw):
    """`garble`: window indexes (0-based) whose S line is made malformed (an extra field), as a flipped UART byte would"""
    out = []
    out.append("=== Aminds IMAGE: r0562-probe [layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on%s disk=spooky_town_fixed.adf] ===" % (" core0-probe=on" if banner else ""))
    if cal: out.append("[C0P] cal n=4096 in_min=%d in_sum=%d full_sum=%d" % (IN, IN * 4096 + 700, FULL * 4096 + 900))
    truth = None
    for i in range(nwin):
        w, truth = synth(5 * (i + 1), bad="extra" if i in garble else kw.get("bad"), **{k: v for k, v in kw.items() if k != "bad"}); out += w
    return "\n".join(out) + "\n", truth

def selftest():
    import os, tempfile
    ok = True
    def run(name, text, want_rc, want_in, want_not=(), clean_in="bound"):
        nonlocal ok
        d = tempfile.mkdtemp(prefix="r0562_selftest.")
        p = os.path.join(d, "cap.log"); open(p, "w").write(text)
        import io, contextlib
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf): rc = main(p, clean_in)
        o = buf.getvalue(); os.remove(p); os.rmdir(d)
        good = rc == want_rc and all(w in o for w in want_in) and not any(w in o for w in want_not)
        print("  [%s] %s (rc=%d, want %d)" % ("PASS" if good else "FAIL", name, rc, want_rc))
        if not good:
            ok = False; print("    output was:\n" + "\n".join("      " + l for l in o.split("\n")[:40]))
        return o
    t, truth = build(clean_pl=6000)
    run("clean 6000 a line: KEPT, the measured clean is read back to the truth", t, 0, ["B KEPT", "median 6000"], ["[PLACEMENT]"])
    t, _ = build(clean_pl=1500)
    run("clean 1500 a line: WITHDRAWN", t, 0, ["B WITHDRAWN", "median 1500"])
    t, _ = build(clean_pl=2100)
    run("clean 2100: just over the threshold, KEPT", t, 0, ["B KEPT"])
    t, _ = build(clean_pl=1900)
    run("clean 1900: just under the threshold, WITHDRAWN", t, 0, ["B WITHDRAWN"])
    hdr, _ = build(nwin=0)
    mix = []
    for i in range(60): mix += synth(5 * (i + 1), clean_pl=3400 if i % 2 else 1200)[0]
    run("windows alternating 1200 / 3400 (median 3400, quartiles straddle 2000 but the median is far from it): the median decides, KEPT, the spread is noted",
        hdr + "\n".join(mix) + "\n", 0, ["B KEPT", "the median decides"], ["B CONTESTED"])
    mix = []
    for i in range(60): mix += synth(5 * (i + 1), clean_pl=1850 if i % 2 else 2150)[0]
    run("windows alternating 1850 / 2150 (median within 10% of 2000, quartiles straddle): CONTESTED, his call", hdr + "\n".join(mix) + "\n", 0, ["B CONTESTED"])
    mix = []
    for i in range(60): mix += synth(5 * (i + 1), clean_pl=1999 if i % 4 == 0 else 3000)[0]
    run("median 3000 with p25 = 1999 (the reviewer's case): the median decides, KEPT, not CONTESTED", hdr + "\n".join(mix) + "\n", 0, ["B KEPT"], ["B CONTESTED"])
    run("banner without core0-probe=on (a UART attached late) but a good cal: the table is printed, NOT DECISIVE, no decision",
        build(banner=False)[0], 1, ["[NOT DECISIVE] the banner", "decision: NOT MADE", "provisional reading", "median 6000"])
    run("no calibration line: capture NULL", build(cal=False)[0], 1, ["[NULL] no [C0P] cal", "decision: NOT MADE"])
    run("every window throttled: fewer than 20 valid windows, no decision", build(thr="0x00050005")[0], 1, ["throttled=0x00050005", "no decision"])
    run("pmu=void on every status line: no decision", build(pmu_ok=False)[0], 1, ["pmu=void", "no decision"])
    run("the window's cyc 5% off the status line's pmu cyc: not read", build(cyc_skew=1.05)[0], 1, ["against the status line's pmu cyc"])
    run("the clean never ran (cut off): not a reading", build(nclean=0)[0], 1, ["the clean ran 0 times"])
    run("lines=10000 in a window: not a window of this instrument", build(lines=10000)[0], 1, ["outside [39000, 80000]"])
    run("every S line with its slots swapped: more than 3 garbled lines, capture NULL", build(bad="order")[0], 1, ["malformed [C0P] line", "[NULL] 60 [C0P] lines do not parse"])
    run("every S line with an extra field: capture NULL", build(bad="extra")[0], 1, ["malformed [C0P] line", "[NULL]"])
    run("ONE garbled S line in 60 windows: only its window is void, the decision is made on the other 59 (the t=25 window is among the t >= 30 ones read)",
        build(garble=(4,))[0], 0, ["[garbled]", "[not read] t=25: a [C0P] line of this window is garbled", "B KEPT"], ["[NULL]"])
    run("three garbled lines: still read (the limit is more than 3)", build(garble=(10, 20, 30))[0], 0, ["B KEPT"], ["[NULL]"])
    run("four garbled lines: capture NULL", build(garble=(10, 20, 30, 40))[0], 1, ["[NULL] 4 [C0P] lines do not parse"])
    t, _ = build(nwin=12)
    run("12 windows only: no decision", t, 1, ["fewer than 20"])
    # N6 and the pre-declared clean-only fallback: 220 steps a line, two brackets a step, 40 cycles each: the instrument is over 10% of the window
    t, _ = build(S_per_line=2200, clean_pl=6000)
    run("every window over N6 (220 steps a line): the clean-only fallback reads the clean, labelled, his call", t, 0, ["CLEAN-ONLY FALLBACK", "B KEPT", "median 6000", "clean-only fallback"], ["[NULL]"])
    t, _ = build(S_per_line=2200, clean_pl=1500)
    run("the same with a clean of 1500: the fallback says WITHDRAWN, labelled", t, 0, ["CLEAN-ONLY FALLBACK", "B WITHDRAWN", "median 1500"])
    t, _ = build(nwin=12, S_per_line=2200)
    run("N6 on 12 windows only: no fallback either, no decision", t, 1, ["fewer than 20"])
    # the clean's nesting: the reader's default (the shipped path: the clean inside `bound`) against a model that nests it there and a model that nests it in `field`
    t, _ = build(clean_pl=6000, clean_in="bound")
    banner, cal, wins, _ = read(t.split("\n"))
    r, y = derive(100, wins[100], cal, "bound")
    chk = [("clean", r["clean"], 6000), ("draw", r["draw"], 4400), ("drain", r["drain"], 540), ("pres_x", r["pres_x"], 300), ("bound_x", r["bound_x"], 100), ("field_x", r["field_x"], 30),
           ("loop_glue", r["loop_glue"], 700), ("cck", r["cck"], 78000)]
    for k, got, want in chk:
        good = abs(got - want) <= max(2.0, 0.002 * want)
        print("  [%s] clean in bound, reader bound: derived %s = %.1f a line (the model's %.1f)" % ("PASS" if good else "FAIL", k, got, want))
        ok = ok and good
    tf, _ = build(clean_pl=6000, clean_in="field")
    banner, cal, wins, _ = read(tf.split("\n"))
    r, y = derive(100, wins[100], cal, "field")
    for k, want in (("clean", 6000), ("bound_x", 100), ("field_x", 30), ("loop_glue", 700), ("cck", 78000)):
        good = abs(r[k] - want) <= max(2.0, 0.002 * want)
        print("  [%s] clean in field, reader field: derived %s = %.1f a line (the model's %d)" % ("PASS" if good else "FAIL", k, r[k], want)); ok = ok and good
    # the WRONG placement must be caught: a model that nests the clean in `field`, read as if it were in `bound`, gives bound_x about -clean (so the arithmetic checks fail) and the reader says so
    r, y = derive(100, wins[100], cal, "bound")
    good = r["bound_x"] < -5000 and abs(r["bf_x"] - 130) <= 1 and abs(r["clean"] - 6000) <= 1 and abs(r["cck"] - 78000) <= 1 and abs(r["loop_glue"] - 700) <= 1
    print("  [%s] wrong nesting (field model read as bound): bound_x = %.0f (about -clean), while bf_x = %.0f, the clean, loop_glue and cck do not move" % ("PASS" if good else "FAIL", r["bound_x"], r["bf_x"])); ok = ok and good
    run("a field-nested capture read with the default placement: the reader says [PLACEMENT]", tf, 0, ["[PLACEMENT]", "B KEPT"])
    run("the same capture read with --clean-in field: no [PLACEMENT]", tf, 0, ["B KEPT"], ["[PLACEMENT]"], clean_in="field")
    run("a bound-nested capture read with --clean-in field: the reader says [PLACEMENT] the other way", t, 0, ["[PLACEMENT]"], clean_in="field")
    # pres_inline per window (cumulative on the status line)
    t, _ = build(inl=3)
    o = run("pres_inline is cumulative on the status line: the per-window delta is printed", t, 0, ["inline am_bus_present drains a window", "median 3, max 3, total"])
    # the work total against S1's O_P: the model's work at t=100 is far from S1's 83,358 (the model's cck is 78,000 + the rest) => the cross-check flags it but the decision stands
    run("the work total outside S1's band is flagged, and the clean decision stands", build()[0], 0, ["cross-check:", "B KEPT"])
    print("SELFTEST: %s" % ("ALL PASS" if ok else "FAIL"))
    return 0 if ok else 1

if __name__ == "__main__":
    a = sys.argv[1:]
    ci = "bound"
    if len(a) >= 2 and a[0] == "--clean-in" and a[1] in ("bound", "field"): ci, a = a[1], a[2:]
    if len(a) == 1 and a[0] == "--selftest": sys.exit(selftest())
    if len(a) != 1:
        print(__doc__); sys.exit(2)
    sys.exit(main(a[0], ci))
