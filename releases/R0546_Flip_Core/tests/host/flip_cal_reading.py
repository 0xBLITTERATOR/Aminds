#!/usr/bin/env python3
"""
flip_cal_reading.py - R0546 Gate 3 part A (ADR-0084 D9, D10, D11, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b;
A-Q6 b"; specs/flip_core.md 9.3, 9.5, 14 C-B7): THE READING OF SITTING (a). It computes; it judges nothing but by the rules written in ADR-0084 D10-D11;
it writes no number into any source (the proposed annotation A-1 is printed as text for the session to review). Its second reader is
flip_cal_reading_2.sh (Perl); the two must agree to the digit on every committed synthetic case (--selftest runs both).

USAGE
  flip_cal_reading.py cal <capture> <photos.csv> [--second-sitting] [--firmware-same yes|no] [--step0-seen N]
      the calibration boot's UART capture and the CSV `photo,step,kind,rows` the SESSION writes after reading Francesco's photographs against the
      ruler (kind A, B, band or unreadable; rows empty, or for band a ';'-separated list of a<row> (an A-begins edge) and b<row> (a B-begins edge)).
      --second-sitting: this is the one extra sitting (or Francesco waived it, C-B7): an unclassified reading is S4 at once.
      --firmware-same: his word (VA1: "the firmware is the one his word names"); absent, VA1's firmware clause is PENDING.
      --step0-seen N: how many of step 0's six screens he saw (his word); N_max is the smaller of that and the count the echoes show honoured.
  flip_cal_reading.py measure <capture>
      the measurement boot (arm M, SPEC 9.5): per 5 s window and in total, cdrop, fdrop, frep, fskip, the fph spread, fage, and the fraction of
      fields repeated or dropped over t = 220-255 s (the finale) and over the whole run; a throttled above 0 is reported (R-FLIP-POWER). Nothing judged.
  flip_cal_reading.py --selftest
EXIT  0 an outcome without a stop; 3 a stop (S1-S4); 4 invalid or unclassified (the one extra sitting; with --second-sitting unclassified is S4: 3); 2 usage.

THE RULES (ADR-0084 D10, D11; SPEC 9.3), as implemented:
  per step: the class of at least two of its three photographs (A, B; or band with the same edge kinds whose rows agree within 2 rho = 32), else
    mixed; fewer than two readable photographs: unreadable. rho = 16 rows, fixed before any photograph is read.
  edges: every edge of a readable band step whose row is in [rho, 511 - rho]; phi_e = phi_1 for an A-begins edge, phi_1 + that step's PRINTED median
    spacing (fsp's first figure) for a B-begins edge. A band step's edge row is the mean of the agreeing photographs' rows (P4's form).
  O1: the exhaustive search over sigma in [25.6, 60] rows/ms (steps of 0.05: s20 = 20 sigma = 512 ... 1200) and phi_w in [0, 20,000) us (steps of
    10 us): with u = (phi_e - phi_w) mod 20,000, an edge is predicted at row sigma u / 1000, visible iff below 512, EXPLAINED iff visible and within
    rho of its row (integer tests: s20 u < 512 x 20,000 and |s20 u - 20,000 row| <= 20,000 rho). The best fit maximises the explained edges, ties
    broken by the smallest largest residual, then the least sum of squares, then the smallest sigma, then the smallest phi_w (the last two only make
    the choice unique; D11 names the first three). V = the (readable step, edge instant) pairs - phi_1 and phi_1 + the step's median spacing - the
    best line predicts at a row in [rho, 511 - rho]. O1 iff explained >= 0.9 x read and read >= 0.9 x V (10 x explained >= 9 x read, 10 x read >= 9 x V).
  O2 (not O1): X = the readable steps reading A, band or mixed; X non-empty and inside a circular span (step 20 next to step 1) of at most
    L_max = ceil((s_max + J) / 1,000 us) steps, s_max the largest printed spacing (fsp's second figure). The first step of X is the start of the
    smallest circular span holding X (the lowest step number among equal spans).
  unclassified: otherwise; it prints the best sub-threshold O1 fit (sigma, phi_w, explained / read, read / V), U at that sigma and J.
  J = (fskew max - fskew min) + frt max over every step line of the capture (exact extremes); U = 20,000 - 512,000 / sigma us (O1);
    e_fit = 2 x SE, SE = 1000 x (s_res / sigma_ls) x sqrt(1/n + (mean(phi_e) - phi_w_ls)^2 / Sxx) from the least-squares line through the explained
    edges (x = phi_w + u, the edge's unwrapped instant; ADR-0084 D11: e_fit is TWICE the standard error); b = (U - J) / 2 - e_fit (O1);
    phi = phi_w + 512,000 / sigma + U / 2 (O1) or phi_1,first - J (O2), reduced into [-10,000, +9,999].
  VA1 the capture is complete (the 20 step lines and the final table) and the firmware is his word's; VA2 throttled=0x00000000 on every step line;
    VA3 at least 16 of the 20 steps are not unreadable. S1 fewer than five buffers granted or honoured; S2 the anchor refused or its period outside
    [19.5, 20.5] ms, or hrt not measured, or 2 x hrt max above 12 ms; S3 (O1) b <= 0; S4 unclassified at the second sitting, or invalid twice.
  the proposed annotation A-1: N_max, phi, b, n_1 (O2: 100; O1: min(100, max(1, floor(b / (24 d)))), d = max |fanc| / n_k, n_k the periods since
    the previous re-anchor - 6 s of periods, 24 s after step 0 - with d = 0 giving 100) and its cost 1 / (12 n_1), H_guard (the smallest whole
    millisecond not below 2 x hrt max), L_late (O1 b / 2; O2 P / 2 = 10,000 us), the F3 bound (O1 b / 2; O2 printed, not bounded).
"""
import math, os, re, subprocess, sys, tempfile

RHO, ROWS, P, STEPS = 16, 512, 20000, 20


def phi1(k):
    return -10000 + 1000 * (k - 1)


def parse_cal(text):
    cap = {"grant": None, "anchor": None, "rounds": {}, "steps": [], "table_end": False, "table_steps": set()}
    for l in text.replace("\r", "").split("\n"):
        m = re.match(r"^\[R0546 CAL\] grant virt_h=(\d+) buffers=(\d+) height=(\d+)", l)
        if m: cap["grant"] = (int(m.group(1)), int(m.group(2)), int(m.group(3)))
        m = re.match(r"^\[R0546 CAL\] anchored period_us=(\d+)", l)
        if m: cap["anchor"] = ("anchored", int(m.group(1)))
        m = re.match(r"^\[R0546 CAL\] anchor refused period_us=(\d+)", l)
        if m: cap["anchor"] = ("refused", int(m.group(1)))
        m = re.match(r"^\[R0546 CAL\] step 0 round (\d+)/2((?: y=\d+:(?:\d+|failed))+)\s*$", l)
        if m: cap["rounds"][int(m.group(1))] = [(int(a), None if b == "failed" else int(b)) for a, b in re.findall(r"y=(\d+):(\d+|failed)", m.group(2))]
        m = re.match(r"^\[R0546 CAL\] (step|table step) (\d+)/20 phi=(-?\d+) fl=(\d+) fskew=(-?\d+)/(-?\d+)/(-?\d+)/(-?\d+) frt=(\d+)/(\d+)/(\d+)/(\d+) "
                     r"hrt=(\d+)/(\d+) fL=(\d+) fanc=(\d+) fsync=(\d+) fsp=(\d+)/(\d+) fmis=(\d+) hfail=(\d+) hage_ms=(\d+) throttled=0x([0-9a-fA-F]{8}) temp_mC=(\d+)\s*$", l)
        if m:
            g = m.groups()
            st = {"step": int(g[1]), "phi": int(g[2]), "fl": int(g[3]), "sk": [int(x) for x in g[4:8]], "rt": [int(x) for x in g[8:12]], "hrt": (int(g[12]), int(g[13])),
                  "fL": int(g[14]), "fanc": int(g[15]), "fsync": int(g[16]), "sp": (int(g[17]), int(g[18])), "fmis": int(g[19]), "hfail": int(g[20]), "hage": int(g[21]),
                  "thr": int(g[22], 16), "temp": int(g[23])}
            if g[0] == "step": cap["steps"].append(st)
            else: cap["table_steps"].add(st["step"])
        if l.startswith("[R0546 CAL] table end"): cap["table_end"] = True
    return cap


def parse_csv(text):
    photos = {}
    for n, l in enumerate(text.replace("\r", "").split("\n")):
        l = l.strip()
        if not l or l.startswith("#") or (n == 0 and l.lower().startswith("photo,")): continue
        f = l.split(",")
        if len(f) < 3: raise ValueError("CSV line %d: %r" % (n + 1, l))
        step, kind, rows = int(f[1]), f[2].strip(), (f[3].strip() if len(f) > 3 else "")
        if kind not in ("A", "B", "band", "unreadable"): raise ValueError("CSV line %d: kind %r" % (n + 1, kind))
        edges = []
        if kind == "band":
            for e in rows.split(";"):
                e = e.strip()
                if not e: continue
                m = re.fullmatch(r"([ab])(\d+)", e)
                if not m: raise ValueError("CSV line %d: edge %r" % (n + 1, e))
                edges.append((m.group(1), int(m.group(2))))
        photos.setdefault(step, []).append((kind, sorted(edges, key=lambda x: (x[1], x[0]))))
    return photos


def step_class(ph):
    readable = [p for p in ph if p[0] != "unreadable"]
    if len(readable) < 2: return ("unreadable", None)
    for cls in ("A", "B"):
        if sum(1 for p in readable if p[0] == cls) >= 2: return (cls, None)
    bands = [p for p in readable if p[0] == "band"]
    for i in range(len(bands)):
        for j in range(i + 1, len(bands)):
            ei, ej = bands[i][1], bands[j][1]
            if len(ei) == len(ej) and ei and all(x[0] == y[0] and abs(x[1] - y[1]) <= 2 * RHO for x, y in zip(ei, ej)):
                return ("band", [(x[0], x[1] + y[1]) for x, y in zip(ei, ej)])      # (kind, row2 = TWICE the mean row: exact integers)
    return ("mixed", None)


def explained(s20, u, row2):
    """the edge at TWICE-row row2 is explained by the line (s20 = 20 sigma) at offset u: visible (s20 u < 512 x 20,000) and within rho (integers)"""
    return s20 * u < 512 * 20000 and abs(2 * s20 * u - 20000 * row2) <= 40000 * RHO


def fit_o1(classes, spacing):
    """-> dict(best (s20, w), ex, nread, V, explained) or None if no edge was read. Exact integer arithmetic (rows carried doubled, row2)."""
    E = []
    for k in range(1, STEPS + 1):
        cls, ed = classes[k]
        if cls == "band":
            for kind, row2 in ed:
                if 2 * RHO <= row2 <= 2 * (ROWS - 1 - RHO):
                    E.append((phi1(k) + (spacing[k] if kind == "b" else 0), row2))
    if not E: return None
    best = None
    for s20 in range(512, 1201):
        cnt = [0] * (P // 10)
        for pe, row2 in E:
            # explained iff ulo <= u <= uhi: 2 s20 u >= 20000 (row2 - 2 rho), 2 s20 u <= 20000 (row2 + 2 rho), s20 u <= 512 x 20000 - 1
            ulo = (20000 * (row2 - 2 * RHO) + 2 * s20 - 1) // (2 * s20)       # the ceiling (the numerator is >= 0: row2 >= 2 rho)
            uhi = min((20000 * (row2 + 2 * RHO)) // (2 * s20), (512 * 20000 - 1) // s20)
            # phi_w = pe - u (mod P) on the 10 us grid: u = pe (mod 10)
            u = ulo + ((pe - ulo) % 10)
            while u <= uhi:
                cnt[((pe - u) % P) // 10] += 1
                u += 10
        for i in range(P // 10):
            if cnt[i] == 0: continue
            if best is None or cnt[i] > best[0]: best = [cnt[i], [(s20, 10 * i)]]
            elif cnt[i] == best[0]: best[1].append((s20, 10 * i))
    if best is None: return {"ex": 0, "nread": len(E), "best": None, "V": 0, "explained": []}
    top = None
    for s20, w in best[1]:
        mr, sse = 0, 0
        for pe, row2 in E:
            u = (pe - w) % P
            if explained(s20, u, row2):
                d = abs(2 * s20 * u - 20000 * row2); mr = max(mr, d); sse += d * d
        key = (mr, sse, s20, w)
        if top is None or key < top: top = key
    _, _, s20, w = top
    V = 0
    for k in range(1, STEPS + 1):
        if classes[k][0] == "unreadable": continue
        for t in (phi1(k), phi1(k) + spacing[k]):
            u = (t - w) % P
            if 20000 * RHO <= s20 * u <= 20000 * (ROWS - 1 - RHO): V += 1
    ex = [(pe, row2, (pe - w) % P) for pe, row2 in E if explained(s20, (pe - w) % P, row2)]
    return {"ex": len(ex), "nread": len(E), "best": (s20, w), "V": V, "explained": ex}


def efit(f):
    """2 x the standard error of the x-intercept of the least-squares line through the explained edges (x = phi_w + u)"""
    s20, w = f["best"]; pts = [(float(w + u), row2 / 2.0) for pe, row2, u in f["explained"]]
    n = len(pts)
    if n < 3: return None, None
    mx = sum(x for x, _ in pts) / n; my = sum(y for _, y in pts) / n
    sxx = sum((x - mx) ** 2 for x, _ in pts); sxy = sum((x - mx) * (y - my) for x, y in pts)
    if sxx == 0 or sxy == 0: return None, None
    b = sxy / sxx; a = my - b * mx; x0 = -a / b
    sres = math.sqrt(sum((y - a - b * x) ** 2 for x, y in pts) / (n - 2))
    se = (sres / abs(b)) * math.sqrt(1.0 / n + (x0 - mx) ** 2 / sxx)
    return 2.0 * se, 1000.0 * b


def reduce_phi(x):
    return ((x + 10000) % 20000) - 10000


def read_cal(cap, photos, second=False, firmware=None, seen=None):
    out, stops, invalid = [], [], []
    steps = cap["steps"]
    by = {}
    for s in steps: by.setdefault(s["step"], s)                      # the first line of each step (a repeated step: its first sweep)
    # VA1
    va1 = all(k in by for k in range(1, STEPS + 1)) and cap["table_end"] and len(cap["table_steps"]) == STEPS
    out.append("VA1 complete capture (20 step lines and the final table): %s; firmware: %s" % ("yes" if va1 else "NO", {"yes": "his word: the same", "no": "his word: NOT the same", None: "PENDING his word"}[firmware]))
    if not va1 or firmware == "no": invalid.append("VA1")
    va2 = bool(steps) and all(s["thr"] == 0 for s in steps)
    out.append("VA2 throttled=0x00000000 on every step line: %s" % ("yes" if va2 else "NO (%s)" % sorted({"0x%08x" % s["thr"] for s in steps if s["thr"]})))
    if not va2: invalid.append("VA2")
    classes = {k: step_class(photos.get(k, [])) for k in range(1, STEPS + 1)}
    nreadable = sum(1 for k in classes if classes[k][0] != "unreadable")
    out.append("VA3 readable steps: %d of 20 (at least 16): %s" % (nreadable, "yes" if nreadable >= 16 else "NO"))
    if nreadable < 16: invalid.append("VA3")
    out.append("classes: " + " ".join("%d:%s" % (k, classes[k][0]) for k in range(1, STEPS + 1)))
    # S1
    g = cap["grant"]; granted = g[1] if g else 0
    honoured = 0
    if cap["rounds"]:
        for nb in range(1, 7):
            ys = [512 * i for i in range(nb)]
            if all(any(y == a and e == a for a, e in cap["rounds"][r]) for r in cap["rounds"] for y in ys): honoured = nb
    nmax = min(granted, honoured) if seen is None else min(granted, honoured, seen)
    out.append("step 0: granted %d buffer(s) (virt_h %s), honoured by the echoes %d%s; N_max = %d" % (granted, g[0] if g else "-", honoured, "" if seen is None else ", seen %d (his word)" % seen, nmax))
    if nmax < 5: stops.append("S1")
    # S2
    hrt_max = max((s["hrt"][1] for s in steps), default=0)
    a = cap["anchor"]
    s2 = a is None or a[0] != "anchored" or not (19500 <= a[1] <= 20500) or hrt_max == 0 or 2 * hrt_max > 12000
    out.append("anchor: %s; hrt max %d us (2 x hrt max %d us; H_guard limit 12,000 us)" % ("%s period_us=%d" % a if a else "no line", hrt_max, 2 * hrt_max))
    if s2: stops.append("S2")
    # J, spacings
    spacing = {k: (by[k]["sp"][0] if k in by else 2000) for k in range(1, STEPS + 1)}
    smax = max((s["sp"][1] for s in steps), default=0)
    J = (max((s["sk"][3] for s in steps), default=0) - min((s["sk"][0] for s in steps), default=0)) + max((s["rt"][3] for s in steps), default=0)
    out.append("J = %d us (fskew %d..%d, frt max %d); s_max = %d us" % (J, min((s["sk"][0] for s in steps), default=0), max((s["sk"][3] for s in steps), default=0), max((s["rt"][3] for s in steps), default=0), smax))
    f = fit_o1(classes, spacing)
    o1 = bool(f and f["best"] and f["nread"] > 0 and 10 * f["ex"] >= 9 * f["nread"] and 10 * f["nread"] >= 9 * f["V"])
    res = {"outcome": None}
    def fitline():
        if not f or not f["best"]: return "no O1 fit (no edge read)"
        s20, w = f["best"]
        return "best O1 fit sigma=%.2f rows/ms phi_w=%d us explained/read=%d/%d read/V=%d/%d U=%.1f us J=%d us" % (s20 / 20.0, w, f["ex"], f["nread"], f["nread"], f["V"], 20000 - 512000.0 * 20 / s20, J)
    hguard = max(1, math.ceil(2 * hrt_max / 1000.0)) if hrt_max else None
    dmax = 0.0
    seen0 = False
    for s in steps:
        nk = (24000000 if not seen0 else 6000000) / (a[1] if a and a[1] else P)
        seen0 = True
        dmax = max(dmax, s["fanc"] / nk)
    if o1:
        s20, w = f["best"]; sigma = s20 / 20.0
        U = 20000 - 512000.0 / sigma
        e, sig_ls = efit(f)
        b = None if e is None else (U - J) / 2.0 - e
        phi = reduce_phi(int(math.floor(w + 512000.0 / sigma + U / 2.0 + 0.5)))   # rounded half up (both readers)
        res.update(outcome="O1")
        out.append("OUTCOME O1: " + fitline())
        out.append("O1: U=%.1f us e_fit=%s us b=%s us phi=%d us" % (U, "-" if e is None else "%.1f" % e, "-" if b is None else "%.1f" % b, phi))
        if b is None or b <= 0: stops.append("S3")
        n1 = 100 if (b is None or dmax == 0) else min(100, max(1, int(math.floor(b / (24 * dmax)))))
        prop = "N_max=%d phi=%d us b=%s us n_1=%d (cost 1/%d) H_guard=%s ms L_late=%s us F3 fanc bound=%s us" % (
            nmax, phi, "-" if b is None else "%.1f" % b, n1, 12 * n1, hguard, "-" if b is None else "%.1f" % (b / 2), "-" if b is None else "%.1f" % (b / 2))
    else:
        X = [k for k in range(1, STEPS + 1) if classes[k][0] in ("A", "band", "mixed")]
        lmax = math.ceil((smax + J) / 1000.0)
        o2, first = False, None
        if X:
            bestspan = None
            for st in X:
                span = max(((i - st) % STEPS) + 1 for i in X)
                if bestspan is None or span < bestspan[0]: bestspan = (span, st)
            o2 = bestspan[0] <= lmax; first = bestspan[1]
        if o2:
            phi = reduce_phi(phi1(first) - J)
            res.update(outcome="O2")
            out.append("OUTCOME O2: X = %s, span %d <= L_max %d, first step %d (phi_1 %d)" % (X, bestspan[0], lmax, first, phi1(first)))
            out.append("O2: phi = phi_1,first - J = %d us" % phi)
            prop = "N_max=%d phi=%d us n_1=100 (cost 1/1200) H_guard=%s ms L_late=10000 us F3 fanc: printed, not bounded" % (nmax, phi, hguard)
        else:
            res.update(outcome="unclassified")
            out.append("OUTCOME unclassified: X = %s, L_max %d; %s" % (X, lmax, fitline()))
            prop = None
            if second: stops.append("S4")
    if invalid and second: stops.append("S4")
    stops = sorted(set(stops))
    out.append("stops: %s" % (", ".join(stops) if stops else "none"))
    out.append("validity: %s" % ("valid" if not invalid else "INVALID (%s)%s" % (", ".join(invalid), "" if not second else " - the second time: S4")))
    if stops:
        out.append("PROPOSED ANNOTATION A-1: none - a stop holds; no number is set (ADR-0084 D10)"); rc = 3
    elif invalid or res["outcome"] == "unclassified":
        out.append("PROPOSED ANNOTATION A-1: none - %s (the one extra sitting)" % ("invalid" if invalid else "unclassified")); rc = 4
    else:
        out.append("PROPOSED ANNOTATION A-1 (for the session to review; nothing is written): " + prop); rc = 0
    return out, rc


def parse_measure(text):
    st = []
    for l in text.replace("\r", "").split("\n"):
        m = re.match(r"^\[R0449 KS\] t=(\d+)s ", l)
        if not m: continue
        fb = re.search(r" flip: on .*? fp=(\d+) cdrop=(\d+) fdrop=(\d+) frep=(\d+) fskip=(\d+) fmis=\d+ fage=(\d+)/(\d+) fph=(\d+)/(\d+)/(\d+) ", l)
        th = re.search(r" throttled=0x([0-9a-fA-F]{8})", l)
        if fb: st.append((int(m.group(1)), [int(x) for x in fb.groups()], int(th.group(1), 16) if th else None))
    return st


def read_measure(text):
    st = parse_measure(text); out = []
    if not st: return ["no status line with a flip: on block"], 4
    out.append("window  t  cuts cdrop fdrop frep fskip  fph p5/p50/p95  fage mean/max")
    prev = None
    for t, v, thr in st:
        fp, cd, fd, fr, fs = v[:5]
        if prev is not None:
            d = [fp - prev[0], cd - prev[1], fd - prev[2], fr - prev[3], fs - prev[4]]
            out.append("w t=%3d %5d %5d %5d %4d %5d  %d/%d/%d  %d/%d" % (t, d[0] + d[1], d[1], d[2], d[3], d[4], v[7], v[8], v[9], v[5], v[6]))
        prev = v
    def frac(t0, t1):
        # the counters are cumulative since the flip core's start: the whole run's baseline is zero at t = 0
        a = [(0, [0] * 10, None)] if t0 == 0 else [x for x in st if x[0] <= t0]; b = [x for x in st if x[0] <= t1]
        if not a or not b or b[-1][0] <= a[-1][0]: return None
        va, vb = a[-1][1], b[-1][1]
        cuts = (vb[0] + vb[1]) - (va[0] + va[1]); ev = (vb[1] - va[1]) + (vb[2] - va[2]) + (vb[3] - va[3])
        return (ev, cuts, a[-1][0], b[-1][0])
    for name, t0, t1 in (("the finale t=220-255 s", 220, 255), ("the whole run", 0, 10 ** 9)):
        r = frac(t0, t1)
        if r is None or r[1] <= 0: out.append("%s: not covered by the capture" % name)
        else: out.append("%s (t=%d..%d s): cdrop + fdrop + frep = %d of %d cuts = %.2f %%" % (name, r[2], r[3], r[0], r[1], 100.0 * r[0] / r[1]))
    thr = sorted({x[2] for x in st if x[2]})
    out.append("throttled: %s" % ("0 on every status line" if not thr else "ABOVE 0 (%s) - R-FLIP-POWER's trigger, reported" % ", ".join("0x%08x" % x for x in thr)))
    return out, 0


# ---------------------------------------------------------------- synthetic cases (deterministic) and the self-test
def synth_capture(steps_fn, grant=6, echoes=None, anchor=("anchored", 19994), thr=0, table=True, hrt_max=480, sk=(1, 9), rt_max=260, sp=(2004, 2011)):
    L = ["=== Aminds IMAGE: r0546-bench-c [layout=default kickstart=no music=on stages=off smp=on flip-core=on flip-cal=on disk=Wb13_1.adf] ===",
         "[R0546 CAL] grant virt_h=%d buffers=%d height=512 pitch=2560" % (512 * grant, grant), "[R0546 CAL] started (buffers=%d mode=CAL)" % grant]
    L.append("[R0546 CAL] anchored period_us=%d r12=270000000" % anchor[1] if anchor[0] == "anchored" else "[R0546 CAL] anchor refused period_us=%d" % anchor[1])
    ys = [0, 512, 1024, 1536, 2048, 2560]
    for r in (1, 2):
        e = echoes or {y: y for y in ys}
        L.append("[R0546 CAL] step 0 round %d/2 " % r + " ".join("y=%d:%s" % (y, "failed" if e.get(y) is None else e[y]) for y in ys))
    def line(tag, k):
        return "[R0546 CAL] %s %d/20 phi=%d fl=600 fskew=%d/2/6/%d frt=140/180/236/%d hrt=310/%d fL=19000 fanc=%d fsync=1 fsp=%d/%d fmis=0 hfail=0 hage_ms=500 throttled=0x%08x temp_mC=45000" % (
            tag, k, phi1(k), sk[0], sk[1], rt_max, hrt_max, 3 if k > 1 else 0, sp[0], sp[1], thr)
    for k in range(1, STEPS + 1): L.append(line("step", k))
    if table:
        L.append("[R0546 CAL] table begin sweep=1")
        for k in range(1, STEPS + 1): L.append(line("table step", k))
        L.append("[R0546 CAL] table end")
    return "\n".join(L) + "\n"


def synth_csv_o1(sigma=26.7, phi_w=3000, spacing=2004, blur=0, unread=(), outliers=(), drop_b=False):
    rows = ["photo,step,kind,rows"]; n = 0
    for k in range(1, STEPS + 1):
        for j in range(3):
            n += 1
            if (k, j) in unread: rows.append("p%03d,%d,unreadable," % (n, k)); continue
            ed = []
            for kind, t in (("a", phi1(k)), ("b", phi1(k) + spacing)):
                u = (t - phi_w) % P; r = sigma * u / 1000.0
                if kind == "b" and drop_b: continue
                if r < ROWS:
                    jitter = ((k * 7 + j * 13) % 9) - 4 + (((k * 31 + j * 17) % (2 * blur + 1)) - blur if blur else 0)
                    rr = int(round(r)) + jitter
                    if 0 <= rr <= ROWS - 1: ed.append("%s%d" % (kind, rr))
            if k in outliers: ed.append("a%d" % (60 + 20 * (k % 5)))                # an edge no line through the others explains
            rows.append("p%03d,%d,%s,%s" % (n, k, "band" if ed else "B", ";".join(ed)))
    return "\n".join(rows) + "\n"


def synth_csv_o2(xsteps=(7, 8, 9), edge_steps=(7, 9)):
    rows = ["photo,step,kind,rows"]; n = 0
    for k in range(1, STEPS + 1):
        for j in range(3):
            n += 1
            if k in edge_steps: rows.append("p%03d,%d,%s,%s" % (n, k, ["band", "A", "B"][(k + j) % 3], "a%d" % (100 + 40 * j) if (k + j) % 3 == 0 else ""))
            elif k in xsteps: rows.append("p%03d,%d,A," % (n, k))
            else: rows.append("p%03d,%d,B," % (n, k))
    return "\n".join(rows) + "\n"


CASES = [   # name, capture builder, csv builder, extra args, expected rc, expected token
    ("o1_clean", lambda: synth_capture(None, sk=(1, 9), rt_max=100), lambda: synth_csv_o1(), [], 0, "OUTCOME O1"),
    ("o1_narrow_j", lambda: synth_capture(None, sk=(0, 2), rt_max=30), lambda: synth_csv_o1(sigma=26.7), [], 0, "OUTCOME O1"),
    ("o1_steep", lambda: synth_capture(None, sk=(0, 2), rt_max=30, sp=(2004, 2004)), lambda: synth_csv_o1(sigma=55.0, phi_w=7000), [], 0, "OUTCOME O1"),
    ("o2_latched", lambda: synth_capture(None), lambda: synth_csv_o2(), [], 0, "OUTCOME O2"),
    ("o2_wrap", lambda: synth_capture(None), lambda: synth_csv_o2(xsteps=(20, 1, 2), edge_steps=(20, 2)), [], 0, "OUTCOME O2"),
    ("o1_partly_explained", lambda: synth_capture(None, sk=(0, 2), rt_max=30), lambda: synth_csv_o1(outliers=(3, 4, 5, 6, 8)), [], 4, "explained/read=36/41"),
    ("o1_too_few_read", lambda: synth_capture(None, sk=(0, 2), rt_max=30), lambda: synth_csv_o1(drop_b=True), [], 4, "OUTCOME unclassified"),
    ("unclassified_blurred_o1", lambda: synth_capture(None, sk=(1, 400), rt_max=1100), lambda: synth_csv_o1(blur=60), [], 4, "OUTCOME unclassified"),
    ("s4_second_sitting", lambda: synth_capture(None, sk=(1, 400), rt_max=1100), lambda: synth_csv_o1(blur=60), ["--second-sitting"], 3, "stops: S4"),
    ("s1_four_buffers", lambda: synth_capture(None, grant=4, echoes={0: 0, 512: 512, 1024: 1024, 1536: 1536, 2048: None, 2560: None}), lambda: synth_csv_o2(), [], 3, "stops: S1"),
    ("s1_echo_refused", lambda: synth_capture(None, echoes={0: 0, 512: 512, 1024: 1024, 1536: 1536, 2048: 0, 2560: 0}), lambda: synth_csv_o2(), [], 3, "stops: S1"),
    ("s2_anchor_refused", lambda: synth_capture(None, anchor=("refused", 20000)), lambda: synth_csv_o2(), [], 3, "S2"),
    ("s2_hrt_large", lambda: synth_capture(None, hrt_max=6500), lambda: synth_csv_o2(), [], 3, "S2"),
    ("s3_o1_no_budget", lambda: synth_capture(None, sk=(1, 9), rt_max=900), lambda: synth_csv_o1(), [], 3, "S3"),
    ("invalid_throttled", lambda: synth_capture(None, thr=0x50005), lambda: synth_csv_o2(), [], 4, "INVALID (VA2)"),
    ("invalid_no_table", lambda: synth_capture(None, table=False), lambda: synth_csv_o2(), [], 4, "INVALID (VA1)"),
    ("invalid_unreadable", lambda: synth_capture(None), lambda: synth_csv_o1(unread=tuple((k, j) for k in range(1, 6) for j in range(2))), [], 4, "VA3"),
    ("firmware_not_same", lambda: synth_capture(None), lambda: synth_csv_o2(), ["--firmware-same", "no"], 4, "INVALID (VA1)"),
    ("seen_five", lambda: synth_capture(None), lambda: synth_csv_o2(), ["--step0-seen", "5"], 0, "N_max = 5"),
]


def synth_measure():
    L = ["=== Aminds IMAGE: r0546-bench-m [layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on disk=State of the Art (Spaceballs).adf] ===",
         "[R0546] flip core: grant ok (virt_h=3072)", "[R0546] flip core: started (nbuf=6 cut=0 phi=0 m=1000)", "[R0546] flip core: anchored period_us=19994 r12=1"]
    fp = cd = fd = fr = fs = 0
    for t in range(5, 265, 5):
        fp += 248 - (t % 3); cd += 0; fd += 2 + (t % 2); fr += 2 + (t % 3 == 0); fs += (1 if t % 60 == 0 else 0)
        L.append("[R0449 KS] t=%ds frame=%d ratio=100 smp=3/3 fifo_empty_drains=0 max_drain_gap_us=9000 flip: on n=6 cut=0 mode=unk phi=0 m=1000 fl=%d fp=%d cdrop=%d fdrop=%d frep=%d fskip=%d fmis=0 "
                 "fage=900/2100 fph=400/9800/19600 fskew=1/2/6/11 frt=140/180/236/251 hrt=310/470 hfail=0 fL=1180 fanc=3 fsync=1 fancbad=0 fstall=0 late=0 early=0 mix=0 hage_ms=300 fstkhw=688 aw: fields=250 throttled=0x00000000 temp_mC=41000"
                 % (t, t * 50, fp - fd, fp, cd, fd, fr, fs))
    return "\n".join(L) + "\n"


def selftest():
    here = os.path.dirname(os.path.abspath(__file__)); syn = os.path.join(here, "cal_synthetic")
    perl = os.path.join(here, "flip_cal_reading_2.sh")
    bad = 0; t = tempfile.mkdtemp(prefix="r0546_cal.")
    try:
        for name, cb, sb, args, want_rc, want_tok in CASES:
            capt, csvt = cb(), sb()
            cp, sp = os.path.join(syn, name + ".log"), os.path.join(syn, name + ".csv")
            committed = os.path.exists(cp) and os.path.exists(sp) and open(cp).read() == capt and open(sp).read() == csvt
            out, rc = read_cal(parse_cal(capt), parse_csv(csvt), second="--second-sitting" in args,
                               firmware=(args[args.index("--firmware-same") + 1] if "--firmware-same" in args else None),
                               seen=(int(args[args.index("--step0-seen") + 1]) if "--step0-seen" in args else None))
            txt = "\n".join(out)
            r2 = subprocess.run(["bash", perl, "cal", cp, sp] + args, capture_output=True, text=True) if committed else None
            agree = committed and r2.returncode == rc and r2.stdout.strip() == txt.strip()
            ok = rc == want_rc and want_tok in txt and agree
            print("  [%s] selftest %s: rc %d (want %d), '%s'%s; the committed case %s; the second reader %s" % (
                "PASS" if ok else "FAIL", name, rc, want_rc, want_tok, "" if want_tok in txt else " ABSENT", "matches" if committed else "DIFFERS (regenerate)",
                "agrees to the digit" if agree else ("disagrees (rc %s)" % (r2.returncode if r2 else "-"))))
            if not ok:
                bad += 1
                if r2 is not None and r2.stdout.strip() != txt.strip():
                    for a, b in zip(txt.split("\n"), r2.stdout.strip().split("\n")):
                        if a != b: print("      python: %s\n      perl:   %s" % (a, b)); break
        mt = synth_measure(); mp = os.path.join(syn, "measure.log")
        out, rc = read_measure(mt); txt = "\n".join(out)
        committed = os.path.exists(mp) and open(mp).read() == mt
        r2 = subprocess.run(["bash", perl, "measure", mp], capture_output=True, text=True) if committed else None
        agree = committed and r2.returncode == rc and r2.stdout.strip() == txt.strip()
        ok = rc == 0 and "the finale" in txt and agree
        print("  [%s] selftest measure: rc %d, the finale and the whole run printed; the committed case %s; the second reader %s" % ("PASS" if ok else "FAIL", rc, "matches" if committed else "DIFFERS", "agrees" if agree else "disagrees"))
        bad += not ok
    finally:
        subprocess.run(["rm", "-rf", t])
    print("flip_cal_reading selftest: %s" % ("every case as declared, both readers agreeing" if not bad else "FAILURES"))
    return 1 if bad else 0


def regenerate():
    here = os.path.dirname(os.path.abspath(__file__)); syn = os.path.join(here, "cal_synthetic"); os.makedirs(syn, exist_ok=True)
    for name, cb, sb, args, want_rc, want_tok in CASES:
        open(os.path.join(syn, name + ".log"), "w").write(cb()); open(os.path.join(syn, name + ".csv"), "w").write(sb())
    open(os.path.join(syn, "measure.log"), "w").write(synth_measure())


def main(a):
    if not a: print(__doc__.split("THE RULES")[0]); return 2
    if a[0] == "--selftest": return selftest()
    if a[0] == "--regenerate-synthetic": regenerate(); return 0
    if a[0] == "measure" and len(a) == 2:
        out, rc = read_measure(open(a[1], encoding="utf-8", errors="replace").read()); print("\n".join(out)); return rc
    if a[0] == "cal" and len(a) >= 3:
        opts = a[3:]
        try:
            fw = opts[opts.index("--firmware-same") + 1] if "--firmware-same" in opts else None
            seen = int(opts[opts.index("--step0-seen") + 1]) if "--step0-seen" in opts else None
        except (IndexError, ValueError):
            print("usage: bad option"); return 2
        out, rc = read_cal(parse_cal(open(a[1], encoding="utf-8", errors="replace").read()), parse_csv(open(a[2], encoding="utf-8").read()),
                           second="--second-sitting" in opts, firmware=fw, seen=seen)
        print("\n".join(out)); return rc
    print("usage: flip_cal_reading.py cal <capture> <photos.csv> [--second-sitting] [--firmware-same yes|no] [--step0-seen N] | measure <capture> | --selftest"); return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
