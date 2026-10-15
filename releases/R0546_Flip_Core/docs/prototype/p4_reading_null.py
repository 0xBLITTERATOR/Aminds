#!/usr/bin/env python3
"""
p4_reading_null.py - R0546 Gate 1 revision 4, PROTOTYPE P4 (non-normative): what the reading rule of ADR-0084 D9.6/D11 does with Phase A under its two physical outcomes
(Gate 2 attempt 3, N17: revision 3's P4 computed a union bound for a question that cannot arise and a Phase B that is gone).  Plain Monte Carlo with the standard library
(no numpy on this machine), fixed seeds, one seed per scenario so the output does not depend on how many processes run it.

The model (every assumption is [model]; none is measured; the landing spread s is exactly what sitting (a) has not measured):
  * Phase A: 20 steps, step k posts A at phi_1(k) = -10,000 + 1,000 (k-1) us and B at phi_1(k) + r (r = 2,000 + U[0, 100] us per frame), every 20,000 us period, 300 frames a step.
  * The firmware applies a post at an instant uniform in [issue, issue + s] (the landing spread; the rule's J = s + 200 us is the instrument's estimate: fskew spread 200 us + the
    round trip, which bounds s from above).
  * LATCHED (O2): the display switches to the last applied buffer at a latch lam (uniform in the period); a frame shows A iff A was applied before lam and B after.  A step whose frames
    all show B (or all A) is periodic: its photographs read B (A) with probability 1 - u (u = 0.05: unreadable).  A step with some A frames and some B frames is NOT periodic: each
    photograph reads A or B (in proportion to the frames) with probability 1 - q, and a non-whole picture (a seam at a uniform row) with probability q, q = 0.3 or 0.7 (the panel's update and the camera's readout).
  * APPLIED AT ONCE (O1): the display reads the new buffer from the row being scanned: an edge at row sigma x (apply instant - scan start) / 1000, sigma uniform in [25.6, 60] rows/ms; a photograph reads each
    visible edge to within +-4 rows (a quarter of a ruler mark), and the edge row differs from frame to frame by sigma x s / 1000 rows.
The rule (ADR-0084 D11): per photograph A, B, band (edges), unreadable; per step the class of at least two of its three photographs (band edges agreeing within 2 rho = 32 rows), else mixed;
fewer than two readable photographs: unreadable.  O1 iff the best (sigma, phi_w) line explains at least 90 % of the edges read, and the edges read are at least 90 % of those the line predicts
visible on the readable steps.  Otherwise O2 iff the steps that read A, band or mixed ("X") are not empty and lie in a circular span of at most ceil((max spacing + J) / 1,000 us) steps (steps that read B or are
unreadable may lie inside the span).  Otherwise unclassified.
"""
import math, random, sys
from multiprocessing import Pool

RHO = 16
ROWS = 512
STEPS = 20
FRAMES = 300
PERIOD = 20000.0


def phi1(k):                                   # k = 1..20
    return -10000.0 + 1000.0 * (k - 1)


# ---------------------------------------------------------------- the physical models
def latched_step(rng, k, lam, s):
    """fraction of the step's frames that show A, latch lam (us, in [-10000, 10000), reduced mod the period), landing spread s."""
    nA = 0
    for _ in range(FRAMES):
        a = phi1(k) + rng.uniform(0, s)
        b = phi1(k) + 2000.0 + rng.uniform(0, 100) + rng.uniform(0, s)
        shown = False
        for m in (-1, 0, 1):
            if a < lam + PERIOD * m < b:
                shown = True
        nA += shown
    return nA / FRAMES


def photo_latched(rng, f, q, u):
    if rng.random() < u:
        return ("unreadable", None)
    if f == 0.0:
        return ("B", None)
    if f == 1.0:
        return ("A", None)
    if rng.random() < q:
        return ("band", [(rng.choice("ab"), rng.uniform(0, ROWS))])         # a seam made by the panel/camera at a uniform row
    return ("A", None) if rng.random() < f else ("B", None)


def photo_o1(rng, k, sigma, phi_w, s, u):
    if rng.random() < u:
        return ("unreadable", None)
    edges = []
    anyvis = False
    for kind, t in (("a", phi1(k)), ("b", phi1(k) + 2000.0 + rng.uniform(0, 100))):
        ua = ((t + rng.uniform(0, s)) - phi_w) % PERIOD
        row = sigma * ua / 1000.0
        if row < ROWS:
            anyvis = True
            row += rng.uniform(-4, 4)
            if RHO <= row <= ROWS - 1 - RHO:
                edges.append((kind, row))
    if not anyvis:
        # no edge on the scanned rows: the picture is whole (both applications fell in the blank): B on top
        return ("B", None)
    return ("band", edges)                                  # an edge within rho of the top or bottom is visible but not counted: a band with fewer countable edges


# ---------------------------------------------------------------- the reading rule
def step_class(photos):
    readable = [p for p in photos if p[0] != "unreadable"]
    if len(readable) < 2:
        return ("unreadable", None)
    for cls in ("A", "B"):
        if sum(1 for p in readable if p[0] == cls) >= 2:
            return (cls, None)
    bands = [p for p in readable if p[0] == "band"]
    if len(bands) >= 2:
        # the edges agree if, for the (single-kind) lists, every edge row lies in a window of range <= 2 rho across the photographs that agree
        for i in range(len(bands)):
            for j in range(i + 1, len(bands)):
                ei, ej = bands[i][1], bands[j][1]
                if len(ei) == len(ej) and all(x[0] == y[0] and abs(x[1] - y[1]) <= 2 * RHO for x, y in zip(sorted(ei), sorted(ej))):
                    return ("band", [((x[1] + y[1]) / 2.0, x[0]) for x, y in zip(sorted(ei), sorted(ej))])
    return ("mixed", None)


def fit_o1(classes, spacing, sig_step, phw_step):
    """returns (is_o1, explained, nread, npred)"""
    E = []                                                      # (phi_e, row)
    for k, (cls, ed) in enumerate(classes, start=1):
        if cls == "band":
            for row, kind in ed:
                if RHO <= row <= ROWS - 1 - RHO:
                    E.append((phi1(k) if kind == "a" else phi1(k) + spacing, row))
    if not E:
        return (False, 0, 0, 0)
    best = None
    sig = 25.6
    while sig <= 60.0 + 1e-9:
        w = 0.0
        while w < PERIOD:
            ex, mr = 0, 0.0
            for pe, row in E:
                u = (pe - w) % PERIOD
                pr = sig * u / 1000.0
                if pr < ROWS:
                    d = abs(pr - row)
                    if d <= RHO:
                        ex += 1
                        if d > mr:
                            mr = d
            key = (ex, -mr)
            if best is None or key > best[0]:
                best = (key, sig, w)
            w += phw_step
        sig += sig_step
    (ex, _), sig, w = best
    npred = 0
    for k, (cls, ed) in enumerate(classes, start=1):
        if cls == "unreadable":
            continue
        for t in (phi1(k), phi1(k) + spacing):
            u = (t - w) % PERIOD
            pr = sig * u / 1000.0
            if RHO <= pr <= ROWS - 1 - RHO:
                npred += 1
    nread = len(E)
    return (ex >= 0.9 * nread and nread >= 0.9 * npred and nread > 0, ex, nread, npred)


def latched_ok(classes, lmax):
    idx = [k for k, (cls, _) in enumerate(classes) if cls in ("A", "band", "mixed")]
    if not idx:
        return False
    n = len(classes)
    best = None
    for start in idx:                                           # the smallest circular span that holds all of X
        span = max(((i - start) % n) + 1 for i in idx)
        if best is None or span < best[0]:
            best = (span, start)
    span, start = best
    return span <= lmax                                         # B steps inside the span are allowed: a partly periodic step can read B by chance


def read_rule(classes, J, spacing_max, sig_step, phw_step):
    o1, ex, nread, npred = fit_o1(classes, 2000.0, sig_step, phw_step)
    if o1:
        return "O1"
    lmax = math.ceil((spacing_max + J) / 1000.0)
    return "O2" if latched_ok(classes, lmax) else "unclassified"


# ---------------------------------------------------------------- scenarios
def scenario(args):
    kind, s, q, trials, seed, sig_step, phw_step = args
    rng = random.Random(seed)
    J = s + 200.0
    out = {"O1": 0, "O2": 0, "unclassified": 0}
    xempty = 0
    spans = []
    for _ in range(trials):
        classes = []
        if kind == "latched":
            lam = rng.uniform(-10000, 10000)
            fs = [latched_step(rng, k, lam, s) for k in range(1, STEPS + 1)]
            for k in range(1, STEPS + 1):
                f = fs[k - 1]
                classes.append(step_class([photo_latched(rng, f, q, 0.05) for _ in range(3)]))
        else:
            sigma = rng.uniform(25.6, 60.0)
            phi_w = rng.uniform(0, PERIOD)
            for k in range(1, STEPS + 1):
                classes.append(step_class([photo_o1(rng, k, sigma, phi_w, s, 0.05) for _ in range(3)]))
        # VA3: at least 16 of 20 steps not unreadable (an invalid sitting is repeated, not read)
        if sum(1 for c in classes if c[0] != "unreadable") < 16:
            continue
        if not any(c[0] in ("A", "band", "mixed") for c in classes):
            xempty += 1
        res = read_rule(classes, J, 2100.0, sig_step, phw_step)
        out[res] += 1
    return (kind, s, q, out, xempty)


def vmin():
    """the fewest edges a fitted line predicts visible on 20 readable steps, over sigma in [25.6, 60] (steps of 0.05), phi_w in [0, 20000) (steps of 250 us), r = 2,000 us, rho = 16"""
    m = None
    sig = 25.6
    while sig <= 60.0 + 1e-9:
        for w in range(0, 20000, 250):
            n = 0
            for k in range(1, STEPS + 1):
                for t in (phi1(k), phi1(k) + 2000.0):
                    pr = sig * ((t - w) % PERIOD) / 1000.0
                    if RHO <= pr <= ROWS - 1 - RHO:
                        n += 1
            m = n if m is None else min(m, n)
        sig += 0.05
    return m


def main():
    trials_l = int(sys.argv[1]) if len(sys.argv) > 1 else 400
    trials_o = int(sys.argv[2]) if len(sys.argv) > 2 else 100
    sig_step, phw_step = 0.2, 100.0
    jobs = []
    seed = 40
    for s in (100.0, 300.0, 600.0, 1000.0, 1800.0):
        for q in (0.3, 0.7):
            seed += 1
            jobs.append(("latched", s, q, trials_l, seed, sig_step, phw_step))
        seed += 1
        jobs.append(("o1", s, 0.0, trials_o, seed, sig_step, phw_step))
    with Pool(4) as pool:
        res = pool.map(scenario, jobs)
    print("== P4. Phase A under its two physical outcomes (ADR-0084 D9.6, D11); %d latched and %d applied-at-once trials per cell; seeds 41..%d" % (trials_l, trials_o, seed))
    print("   (the fit's grid here is sigma step 0.2 rows/ms, phi_w step 100 us; the reading script's is 0.05 and 10 us; a trial with fewer than 16 readable steps is an invalid sitting and is not read)")
    print("   the fewest edges a fitted line predicts visible on 20 readable steps over the whole sigma range: V_min = %d" % vmin())
    print("   spread s = the firmware's landing spread in us; q = the chance a non-periodic photograph is non-whole (latched only); read as: O1 / O2 / unclassified")
    for kind, s, q, out, xempty in res:
        n = sum(out.values())
        tag = "applied at once" if kind == "o1" else "latched, q=%.1f" % q
        print("   %-17s s=%5d us : %4d read   O1 %5.1f %%   O2 %5.1f %%   unclassified %5.1f %%   (X empty %d)" % (tag, s, n, 100.0 * out["O1"] / n, 100.0 * out["O2"] / n, 100.0 * out["unclassified"] / n, xempty))


if __name__ == "__main__":
    main()
