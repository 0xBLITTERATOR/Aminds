#!/usr/bin/env python3
"""R0538 Go/No-Go (specs/go_no_go_computation.md revision 2; ADR-0077 D1-D5, D7 ratified by Francesco 2026-10-10, "A-Q1: si").

    python3 -I -B go_no_go.py --selftest
    python3 -I -B go_no_go.py LOG1 LOG2 LOG3 LOG4      # the four R0537 K-LP captures, in the order of SPEC section 1

Computes, from the four committed K-LP captures of R0537 and nothing else, G = S / T of the acceptance set's heaviest phase, the bar S / 96,450,
the uncertainty delta (eight components), the rule's verdict and what is printed beside it. It DECIDES NOTHING: the report ends with a
RECOMMENDATION; the decision is Francesco's, in words, at Gate 5 (ADR-0077 D6). It reads no hardware, writes no file, touches no src/.

R0537's harness (tests/host/lprof_sitting_rule.py) is imported by path with a sha256 check (SPEC 1) and re-implements none of it: parse, judge,
window_rows, means, csum, stall, pool_hist, TICK_CYC, OFF, CL are the harness's.

Exit codes: 0 the report is complete (whatever the verdict: a GO is never a green exit and a NO-GO is not an error); 1 a precondition fails
(L1-L7, the window predicate, the counts, a self-test failure); 2 usage; 3 a hash mismatch (a capture or the harness).
"""
import contextlib
import hashlib
import importlib.util
import io
import math
import os
import statistics
import sys
import tempfile

TOOL = "go_no_go.py"
SPEC_REV = "revision 2"
HERE = os.path.dirname(os.path.abspath(__file__))
RELEASES = os.path.normpath(os.path.join(HERE, "..", "..", ".."))
HARNESS_DIR = os.path.join(RELEASES, "R0537_Line_Profile", "tests", "host")
HARNESS_PATH = os.path.join(HARNESS_DIR, "lprof_sitting_rule.py")
HARNESS_SHA = "f2bf0d85ae57829660aa3644f311f55ee397d5ccc74a29754d20b563d302f065"
GRAMMAR_PATH = os.path.join(HARNESS_DIR, "check_log_grammar.sh")
GRAMMAR_SHA = "d6eb2f38439c1ed010964b48dae9229de5821743f1b2c5cc10423f2344dd42b7"
# SPEC 1: the four committed captures, in this order (name, title, sha256)
CAPTURES = [
    ("01-k-lp-sota-1.log", "sota", "d0f3574b85b8353b19fe719ec530229771b3e2c00f7181ef1639ae0569975021"),
    ("02-k-lp-sota-2.log", "sota", "e182216da3480878976c5e4d05006b790612014e0961166ea7532051e83ca64f"),
    ("03-k-lp-capricorn.log", "capricorn", "5f97eec2c801f22cc3df1711493c2da8fd24f51e240befbc9e0c1131727f1045"),
    ("04-k-lp-wb13.log", "wb13", "681c4ba0e4fe93a77bb703e55313fd50cd08490ac135db17ef1b7c974bad7394"),
]
TITLES = ("sota", "capricorn", "wb13")
TITLE_NAME = {"sota": "State of the Art", "capricorn": "Capricorn One", "wb13": "Workbench 1.3"}
BAR_CYC = 96450.0                 # the real-time PAL line in core cycles (SPEC 2.3; the harness's BAR_CYC, cross-checked in a real run)
ALLOWANCE = 0.063                 # component 8: 6.3 % of T (R-LAYOUT-LOTTERY's size, SPEC 2.6 row 8)
GRAIN_BIN = 64.0                  # half a 128-cycle e bin (component 7)
REF_RATIO = 95                    # the Frozen Reference's last ratio reading (context only, SPEC 2.9)
X_VALID = 8192.0                  # the formula's validity limit for x (SPEC 5)

L = None                          # the harness module, set by load_harness()


class Stop(Exception):
    def __init__(self, code, msg):
        Exception.__init__(self, msg)
        self.code = code
        self.msg = msg


# ----------------------------------------------------------------------------------------------------------------------------------
# inputs and the harness
def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        h.update(f.read())
    return h.hexdigest()


def load_harness(path=HARNESS_PATH, sha=HARNESS_SHA, gpath=GRAMMAR_PATH, gsha=GRAMMAR_SHA):
    """Imports R0537's harness by path after checking its sha256 and its grammar script's. Returns the info lines. Exit 3 on a mismatch."""
    global L
    info = []
    for p, want, nm in ((path, sha, "lprof_sitting_rule.py"), (gpath, gsha, "check_log_grammar.sh")):
        if not os.path.isfile(p):
            raise Stop(3, "harness file missing: %s" % nm)
        got = sha256_file(p)
        if got != want:
            raise Stop(3, "HASH MISMATCH: %s is %s, expected %s" % (nm, got, want))
        info.append("%s sha256 %s OK" % (nm, got))
    spec = importlib.util.spec_from_file_location("lprof_sitting_rule", path)
    L = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(L)
    return info


def check_inputs(paths, expected=CAPTURES):
    """Names, then hashes. Exit 2 on a wrong name or order, 3 on a hash mismatch (no verdict). Returns the info lines."""
    if len(paths) != len(expected):
        raise Stop(2, "want %d captures, got %d" % (len(expected), len(paths)))
    info = []
    for i, (p, (name, _title, sha)) in enumerate(zip(paths, expected), 1):
        if os.path.basename(p) != name:
            raise Stop(2, "capture %d is %s, expected %s (the order of SPEC section 1)" % (i, os.path.basename(p), name))
        if not os.path.isfile(p):
            raise Stop(2, "no such file: %s" % p)
        got = sha256_file(p)
        if got != sha:
            raise Stop(3, "HASH MISMATCH: %s is %s, expected %s" % (name, got, sha))
        info.append("%s sha256 %s OK" % (name, got))
    return info


def derived_valid(b):
    """SPEC 1: the window predicate, re-derived from b['use']: in use, t >= 30, late == fields, throttled == 0x00000000."""
    return [w for w in b["use"] if w["t"] >= 30 and w["fields"] is not None and w["late"] == w["fields"] and w["thr"] == "0x00000000"]


def preconditions(boots, res):
    """SPEC 1: exit 1 if any is not met. Returns nothing."""
    bad = []
    for tag, why, _ev in res:
        for k in ("L1", "L2", "L3", "L4", "L5", "L6", "L7"):
            if why[k]:
                bad.append("%s: %s fails" % (tag, k))
    for bi, b in enumerate(boots, 1):
        if [id(w) for w in derived_valid(b)] != [id(w) for w in b["valid"]]:
            bad.append("boot %d (%s): the harness's valid list differs from the window predicate" % (bi, b["title"]))
    for t in TITLES:
        bs = [b for b in boots if b["title"] == t]
        n = sum(len(derived_valid(b)) for b in bs)
        if not bs:
            bad.append("no boot of %s" % TITLE_NAME[t])
        elif n < 20:
            bad.append("%s has %d valid windows (want >= 20)" % (TITLE_NAME[t], n))
    if len([b for b in boots if b["title"] == "sota"]) != 2:
        bad.append("State of the Art needs exactly two boots (component 1 is undefined otherwise)")
    if bad:
        raise Stop(1, "precondition failed: " + "; ".join(bad))


# ----------------------------------------------------------------------------------------------------------------------------------
# the computation
def pool_title(bs, cls="1"):
    """SPEC 2.1: (C, Xbar) of a title pooled line-weighted over the valid windows of its boots; class `cls` in place of class 1 for V6/V7."""
    V = [(b, w) for b in bs for w in derived_valid(b)]
    lo = sum(w["bar"][k]["lines"] for b, w in V for k in L.OFF)
    cpl_off = sum(w["bar"][k]["cpl"] * w["bar"][k]["lines"] for b, w in V for k in L.OFF) / lo
    lc = sum(w["bar"][cls]["lines"] for b, w in V)
    cpl_c = sum(w["bar"][cls]["cpl"] * w["bar"][cls]["lines"] for b, w in V) / lc
    xbar = sum(w["bar"][cls]["xsv"] for b, w in V) / lc
    return cpl_c - cpl_off - xbar, xbar


def build_context(boots):
    """The records of every valid window with the harness's window_rows, the heaviest-phase margins, the pairs, rho and eps."""
    ctx = {"boots": boots, "by_title": {}, "cx": {}, "recs": [], "by_rec_title": {}}
    gi_of = {id(b): i for i, b in enumerate(boots)}
    for t in TITLES:
        bs = [b for b in boots if b["title"] == t]
        ctx["by_title"][t] = bs
        Cp, Xb = pool_title(bs)
        ctx["cx"][t] = (Cp, Xb)
        ctx["by_rec_title"][t] = []
        for bi, b in enumerate(bs):
            vb = dict(b)
            vb["valid"] = derived_valid(b)
            rows = L.window_rows(vb, Cp, Xb)
            if len(rows) != len(vb["valid"]):
                raise Stop(1, "precondition failed: %s boot %d has valid windows without four e histograms" % (t, bi + 1))
            for r, w in zip(rows, vb["valid"]):
                r["title"], r["bi"], r["gi"], r["b"], r["w"] = t, bi, gi_of[id(b)], b, w
                r["Cp"], r["Xb"] = Cp, Xb
                r["mc"] = BAR_CYC - r["T"][4, "max"]
                r["mg"] = r["G"][4, "max"] - r["S"] / BAR_CYC
                ctx["recs"].append(r)
                ctx["by_rec_title"][t].append(r)
    # component 1's rho (SPEC 2.6 row 1): the two State of the Art boots, windows matched by t
    ra = {r["t"]: r for r in ctx["by_rec_title"]["sota"] if r["bi"] == 0}
    rb = {r["t"]: r for r in ctx["by_rec_title"]["sota"] if r["bi"] == 1}
    matched = sorted(set(ra) & set(rb))
    if not matched:
        raise Stop(1, "precondition failed: the two State of the Art boots share no window")
    ctx["rho"] = max(abs(ra[t]["G"][4, "max"] - rb[t]["G"][4, "max"]) / ((ra[t]["G"][4, "max"] + rb[t]["G"][4, "max"]) / 2) for t in matched)
    ctx["rho_n"] = len(matched)
    # component 6's eps (SPEC 2.6 row 6): over ALL valid windows of the acceptance set
    ctx["eps"], ctx["eps_at"] = 0.0, None
    for r in ctx["recs"]:
        f, p = r["w"]["bar"], r["w"]["lp"]
        got = sum(p[k]["i"] + p[k]["d"] for k in L.OFF)
        ref = sum(f[k]["cpl"] * f[k]["lines"] for k in L.OFF)
        lines = sum(f[k]["lines"] for k in L.OFF)
        e = abs(got - ref) / lines
        if ctx["eps_at"] is None or e > ctx["eps"]:
            ctx["eps"], ctx["eps_at"] = e, (r["title"], r["bi"] + 1, r["t"])
    return ctx


def heaviest(recs):
    """SPEC 2.4: the window with the smallest cycle margin m_c = 96,450 - T^4(max); ties to the smaller t, then the earlier capture.
    Also the window with the smallest G margin; the two selectors' agreement."""
    Hc = min(recs, key=lambda r: (r["mc"], r["t"], r["gi"]))
    Hg = min(recs, key=lambda r: (r["mg"], r["t"], r["gi"]))
    return Hc, Hg


def half_sample(r):
    """SPEC 2.6 row 2 for one window: |G_A - G_B| / 2 from class A alone and class B alone, the same e^4 histogram, C, Xbar and x."""
    b, w = r["b"], r["w"]
    c, f = b["c"], w["bar"]
    h = L.pool_hist(w)[4]
    x = r["xd"][2]
    out = []
    for k in L.OFF:
        m = L.means(L.csum(w, (k,)), c)
        kap = c["dtot"] + m["spans"] * c["stot"] + c["merge"] / (f[k]["lines"] / f[k]["nf"])
        Sk = f[k]["cpl"] - kap
        Tk = m["B"] + r["Xb"] + r["Cp"] + L.stall(h, x, r["Cp"])
        out.append(Sk / Tk)
    return abs(out[0] - out[1]) / 2


def c_window(r):
    """C_w = cpl_1,w - cplw - xsv_1,w / lines_1,w (SPEC 2.6 row 3)."""
    f = r["w"]["bar"]
    return f["1"]["cpl"] - r["cplw"] - f["1"]["xsv"] / f["1"]["lines"]


def components(ctx, H):
    """The eight components of delta for the window H (SPEC 2.6) with their inputs. Components 1 and 6 are the set's; 2-5 are H's title's."""
    S, T = H["S"], H["T"][4, "max"]
    G = S / T

    def dG(d):                                              # SPEC 2.5
        return G - S / (T + d)
    comp, inp = {}, {}
    comp[1] = ctx["rho"] * G
    inp[1] = "rho %.3f %% over %d matched windows" % (100 * ctx["rho"], ctx["rho_n"])
    trs = ctx["by_rec_title"][H["title"]]
    aa = [(half_sample(r), r) for r in trs]
    worst = max(aa, key=lambda a: a[0])
    comp[2] = worst[0]
    inp[2] = "worst of %d windows: boot %d t=%d" % (len(trs), worst[1]["bi"] + 1, worst[1]["t"])
    sd = statistics.pstdev([c_window(r) for r in trs])
    comp[3] = dG(2 * sd)
    inp[3] = "sigma_C %.1f cycles (population sd over %d windows) -> %.1f cycles" % (sd, len(trs), 2 * sd)
    comp[4] = abs(H["G"][4, "p50"] - H["G"][4, "max"])
    inp[4] = "G(p50) %.4f against G(max) %.4f" % (H["G"][4, "p50"], H["G"][4, "max"])
    c = H["b"]["c"]
    spans = L.means(L.csum(H["w"], L.OFF), c)["spans"]
    srange = max(c["sin"]) - min(c["sin"])
    comp[5] = dG(srange * spans)
    inp[5] = "s_in %s, range %d x %.3f spans = %.1f cycles" % ("/".join(map(str, c["sin"])), srange, spans, srange * spans)
    comp[6] = dG(ctx["eps"])
    inp[6] = "eps %.1f cycles (%s boot %d t=%d)" % ((ctx["eps"],) + ctx["eps_at"])
    comp[7] = dG(GRAIN_BIN + L.TICK_CYC)
    inp[7] = "%.1f cycles (half a bin + one tick)" % (GRAIN_BIN + L.TICK_CYC)
    comp[8] = dG(ALLOWANCE * T)
    inp[8] = "%.1f cycles (6.3 %% of T)" % (ALLOWANCE * T)
    stat = sum(comp[k] for k in (1, 2, 3, 4, 5, 6, 7))
    quad = math.sqrt(sum(comp[k] ** 2 for k in (1, 2, 3, 4, 5, 6, 7)))
    delta = stat + comp[8]
    return dict(comp=comp, inp=inp, stat=stat, quad=quad, delta=delta)


def decide(G, delta, bar):
    """SPEC 2.8: GO iff G - delta >= bar and G - delta > 1. No tolerance; the two margins are returned."""
    x = G - delta
    first = x >= bar
    second = x > 1.0
    return dict(verdict="GO" if (first and second) else "NO-GO", first=first, second=second, m1=x - bar, m2=x - 1.0)


def as_received(G, delta, bar):
    """SPEC 2.8: R0533 Q4 as received, delta on the second condition only."""
    return G >= bar and G > 1.0 + delta


def within(G, delta, bar):
    """SPEC 2.8: the INCONCLUSIVE flag, |G - bar| < delta."""
    return abs(G - bar) < delta


def evaluate(ctx, H):
    S, T = H["S"], H["T"][4, "max"]
    G = S / T
    bar = S / BAR_CYC
    cm = components(ctx, H)
    d = decide(G, cm["delta"], bar)
    d.update(cm)
    d.update(H=H, S=S, T=T, G=G, bar=bar, r=100.0 * BAR_CYC / S, flag=within(G, cm["delta"], bar), recd=as_received(G, cm["delta"], bar))
    return d


def stall_shift_point(h, x, C, s):
    """SPEC 5, the beside-core break-even: every e of the histogram shifted by s; bins at midpoint, overflow through its sum, the underflow
    bin as a point mass at its mean -us/un (an approximation the exact bound brackets)."""
    tot = 0.0
    for i, c in h["b"].items():
        v = -L.E_LO + 128 * i + 64 + s + x - C
        if v > 0:
            tot += c * v
    tot += h["os"] + h["on"] * (s + x - C)
    if h["un"]:
        v = -h["us"] / h["un"] + s + x - C
        if v > 0:
            tot += h["un"] * v
    return tot / h["n"]


def breakevens(ctx, H):
    """SPEC 5 on H, g4, x max."""
    w = H["w"]
    h = L.pool_hist(w)[4]
    xm = H["xd"][2]
    B, Xb, Cp = H["B"], H["Xb"], H["Cp"]
    T = H["T"][4, "max"]
    out = {"slack": BAR_CYC - T, "slack_T": (BAR_CYC - T) / T, "slack_line": (BAR_CYC - T) / BAR_CYC}
    lo, hi = Cp, BAR_CYC
    if B + Xb + hi + L.stall(h, xm, hi) <= BAR_CYC:
        out["C"] = None
    else:
        for _ in range(100):
            mid = (lo + hi) / 2
            if B + Xb + mid + L.stall(h, xm, mid) > BAR_CYC:
                hi = mid
            else:
                lo = mid
        out["C"] = lo
    out["Cp"] = Cp
    lo, hi = 0.0, 200000.0
    if B + Xb + Cp + stall_shift_point(h, xm, Cp, hi) <= BAR_CYC:
        out["s"] = None
    else:
        for _ in range(100):
            mid = (lo + hi) / 2
            if B + Xb + Cp + stall_shift_point(h, xm, Cp, mid) > BAR_CYC:
                hi = mid
            else:
                lo = mid
        out["s"] = lo
    out["Y4"] = H["Y"][4]
    out["T_valid"] = B + Xb + Cp + L.stall(h, X_VALID, Cp)
    out["x_root"] = None
    if out["T_valid"] >= BAR_CYC:
        lo, hi = 0.0, X_VALID
        for _ in range(100):
            mid = (lo + hi) / 2
            if B + Xb + Cp + L.stall(h, mid, Cp) > BAR_CYC:
                hi = mid
            else:
                lo = mid
        out["x_root"] = lo
    return out


def variants(ctx, ev):
    """SPEC 4: V0-V9 for H. Each row: (id, name, G, bar, delta used)."""
    H, G, bar, delta = ev["H"], ev["G"], ev["bar"], ev["delta"]
    S = ev["S"]
    ratio = H["w"]["ratio"]
    wbar = 100.0 / ratio
    uT1 = S / H["Tu"][1, "max"]
    bs = ctx["by_title"][H["title"]]
    C3, X3 = pool_title(bs, "3")
    h = L.pool_hist(H["w"])[4]
    xm = H["xd"][2]
    X1 = H["Xb"]
    T6 = H["B"] + X1 + C3 + L.stall(h, xm, C3)
    T7 = H["B"] + X3 + C3 + L.stall(h, xm, C3)
    margin = G - bar
    rows = [
        ("V0", "headline (g4, x max)", G, bar, delta),
        ("V1", "g1, x max", H["G"][1, "max"], bar, delta),
        ("V2", "uT of g1", uT1, bar, delta),
        ("V3", "bar from the window ratio (%d; %.4f)" % (ratio, wbar), G, wbar, delta),
        ("V4", "uT of g1 and the window-ratio bar", uT1, wbar, delta),
        ("V5", "x = p50", H["G"][4, "p50"], bar, delta),
        ("V6", "C from class 3 (C_3 %.1f against C_1 %.1f; X as class 1)" % (C3, H["Cp"]), S / T6, bar, delta),
        ("V7", "C and X both from class 3 (X_3 %.1f)" % X3, S / T7, bar, delta),
        ("V8", "delta = 0", G, bar, 0.0),
        ("V9", "delta = the margin (the write-side trigger point)", G, bar, margin),
    ]
    return rows, wbar, uT1


def fx(x, p=4):
    return "%.*f" % (p, x)


def zero(x):
    return 0.0 if abs(x) < 1e-12 else x


def report(ctx, res, info, ev, evg, hs_agree, harness_selftest):
    """The deterministic report R1-R10 (SPEC 3). Returns the text."""
    out = []
    P = out.append
    H = ev["H"]
    recs = ctx["recs"]
    P("=== R1 HEADER ===")
    P("%s (R0538 Go/No-Go, specification %s); ADR-0077 D1-D5 and D7 ratified 2026-10-10 (A-Q1); the decision (D6) is not made here." % (TOOL, SPEC_REV))
    for l in info:
        P("  " + l)
    P("  harness self-test: %s" % harness_selftest)
    for tag, why, _ev in res:
        P("  %s: %s" % (tag, " ".join("%s %s" % (k, "FAILS" if why[k] else "HOLDS") for k in ("L1", "L2", "L3", "L4", "L5", "L6", "L7"))))
    P("  valid windows (t >= 30, late == fields, throttled 0x0): " + ", ".join(
        "%s %d" % (TITLE_NAME[t], len(ctx["by_rec_title"][t])) for t in TITLES) + "; total %d" % len(recs))
    P("")
    P("=== R2 PER-WINDOW TABLE (title, boot, t, ratio, S, T4(max), G4(max), m_c, m_G) ===")
    P("  %-17s %4s %4s %5s %10s %10s %7s %10s %8s" % ("title", "boot", "t", "ratio", "S", "T4max", "G4max", "m_c", "m_G"))
    for t in TITLES:
        for r in ctx["by_rec_title"][t]:
            P("  %-17s %4d %4d %5s %10s %10s %7s %10s %8s" % (TITLE_NAME[t], r["bi"] + 1, r["t"], r["w"]["ratio"], fx(r["S"], 1), fx(r["T"][4, "max"], 1),
                                                           fx(r["G"][4, "max"]), fx(r["mc"], 1), fx(r["mg"])))
    P("")
    P("=== R3 THE HEAVIEST PHASE ===")
    P("  the 5 smallest cycle margins m_c = %d - T4(max):" % BAR_CYC)
    for r in sorted(recs, key=lambda r: (r["mc"], r["t"], r["gi"]))[:5]:
        P("    %-17s boot %d t=%d s  m_c %s  m_G %s  G %s" % (TITLE_NAME[r["title"]], r["bi"] + 1, r["t"], fx(r["mc"], 1), fx(r["mg"]), fx(r["G"][4, "max"])))
    P("  H (smallest cycle margin) = %s boot %d t=%d s" % (TITLE_NAME[H["title"]], H["bi"] + 1, H["t"]))
    if hs_agree:
        P("  selector agreement: the G-margin selector picks the same window")
    else:
        Hg = evg["H"]
        P("  SELECTOR DISAGREEMENT: the G-margin selector picks %s boot %d t=%d s; the whole rule is printed for both (R6)." % (
            TITLE_NAME[Hg["title"]], Hg["bi"] + 1, Hg["t"]))
    P("")
    stallv = H["T"][4, "max"] - H["B"] - H["Xb"] - H["Cp"]
    P("=== R4 THE STATISTIC (H, g4, x = the window's x_d max) ===")
    P("  cpl_OFF %s  kappa %s  S = cpl_OFF - kappa = %s" % (fx(H["cplw"], 1), fx(H["kappa"], 1), fx(ev["S"], 1)))
    P("  Bbar %s  Xbar %s  C %s  x_d max %s cycles  Stall %s" % (fx(H["B"], 1), fx(H["Xb"], 1), fx(H["Cp"], 1), fx(H["xd"][2], 1), fx(stallv, 1)))
    P("  T = Bbar + Xbar + C + Stall = %s" % fx(ev["T"], 1))
    P("  G = S / T = %s" % fx(ev["G"]))
    P("  r = 100 x %d / S = %s ; the bar 100/r = S / %d = %s" % (BAR_CYC, fx(ev["r"], 2), BAR_CYC, fx(ev["bar"])))
    P("")
    P("=== R5 DELTA (the eight components) ===")
    for k in range(1, 9):
        P("  c%d = %s   %s" % (k, fx(ev["comp"][k], 5), ev["inp"][k]))
    P("  delta_stat (c1..c7 linear) = %s ; delta_quad (printed, not used) = %s ; delta = delta_stat + c8 = %s" % (
        fx(ev["stat"], 5), fx(ev["quad"], 5), fx(ev["delta"], 5)))
    P("")
    P("=== R6 THE RULE (GO iff G - delta >= bar and G - delta > 1) ===")

    def rule(e, label):
        P("  %s: %s boot %d t=%d s" % (label, TITLE_NAME[e["H"]["title"]], e["H"]["bi"] + 1, e["H"]["t"]))
        P("    G %s  delta %s  G - delta %s  bar %s" % (fx(e["G"]), fx(e["delta"], 5), fx(e["G"] - e["delta"]), fx(e["bar"])))
        P("    condition 1: G - delta >= bar : %s (margin %s)" % ("HOLDS" if e["first"] else "FAILS", fx(e["m1"], 6)))
        P("    condition 2: G - delta > 1    : %s (margin %s)" % ("HOLDS" if e["second"] else "FAILS", fx(e["m2"], 6)))
        P("    the rule says: %s" % e["verdict"])
        if e["verdict"] == "NO-GO":
            P("    the rule is not met on: %s" % ("both conditions" if not e["first"] and not e["second"] else
                                                "condition 1 (G - delta >= bar)" if not e["first"] else "condition 2 (G - delta > 1)"))
        if e["flag"]:
            P("    INCONCLUSIVE: G lies within delta of the bar (|G - bar| = %s < delta = %s); the verdict being NO-GO (the rule is not met)." % (
                fx(abs(e["G"] - e["bar"])), fx(e["delta"], 5)) if e["verdict"] == "NO-GO" else
              "    INCONCLUSIVE: G lies within delta of the bar (|G - bar| = %s < delta = %s)." % (fx(abs(e["G"] - e["bar"])), fx(e["delta"], 5)))
            P("    R0537 Q4: the write side (R-BAR-WRITESIDE) is measured when G lies within delta of the bar; the decision waits for Francesco.")
        P("    AS RECEIVED (R0533 Q4, delta on the second condition only): %s" % ("GO" if e["recd"] else "NO-GO"))
    rule(ev, "rule on H")
    if not hs_agree:
        rule(evg, "rule on the G-margin window")
    P("")
    P("=== R7 BESIDE THE VERDICT (context) ===")
    rows, wbar, uT1 = variants(ctx, ev)
    P("  g1: G1(max) = %s ; uT (the spans that stay on core 0): S / Tu1(max) = %s" % (fx(H["G"][1, "max"]), fx(uT1)))
    P("  window-ratio bar: 100 / ratio = 100 / %d = %s (the status line's ratio of H's window)" % (H["w"]["ratio"], fx(wbar)))
    tref = 100.0 * BAR_CYC / REF_RATIO
    P("  context only, STALE (another image and day): the Frozen Reference's last ratio reading %d (R0499-OQ1): T_ref = 100 x %d / %d = %s cycles ; T_ref / T_H = %s" % (
        REF_RATIO, BAR_CYC, REF_RATIO, fx(tref, 1), fx(tref / ev["T"])))
    P("")
    P("=== R8 ROBUSTNESS (printed, not judged; none of these is the verdict) ===")
    P("  %-3s %-60s %7s %7s %8s %12s" % ("V", "variant", "G", "bar", "G - bar", "G-delta-bar"))
    for vid, name, Gv, barv, dv in rows:
        P("  %-3s %-60s %7s %7s %8s %12s" % (vid, name, fx(Gv), fx(barv), fx(Gv - barv), fx(zero(Gv - dv - barv))))
    P("")
    P("=== R9 CONTEXT ===")
    P("  per-title heaviest window (the cycle-margin selector of 2.4 inside the title), with its own delta (c1 = rho x G, c6 as for H, c2-c5 from the title):")
    for t in TITLES:
        Ht = min(ctx["by_rec_title"][t], key=lambda r: (r["mc"], r["t"], r["gi"]))
        e = evaluate(ctx, Ht)
        P("    %-17s boot %d t=%d: G %s bar %s delta %s G-delta %s margin %s cycles; the rule says %s%s" % (
            TITLE_NAME[t], Ht["bi"] + 1, Ht["t"], fx(e["G"]), fx(e["bar"]), fx(e["delta"], 5), fx(e["G"] - e["delta"]), fx(Ht["mc"], 1), e["verdict"],
            " (INCONCLUSIVE)" if e["flag"] else ""))
    P("  title means (line-weighted over the valid windows): S, T4(max), S/T")
    for t in TITLES:
        rs = ctx["by_rec_title"][t]
        N = sum(r["n"] for r in rs)
        mS = sum(r["n"] * r["S"] for r in rs) / N
        mT = sum(r["n"] * r["T"][4, "max"] for r in rs) / N
        P("    %-17s %d windows: S %s  T %s  S/T %s" % (TITLE_NAME[t], len(rs), fx(mS, 1), fx(mT, 1), fx(mS / mT)))
    P("  windows with T above %d cycles:" % BAR_CYC)
    for g in (1, 4):
        for xn in ("p50", "p99", "max"):
            per = []
            for t in TITLES:
                rs = ctx["by_rec_title"][t]
                per.append("%d of %d" % (sum(1 for r in rs if r["T"][g, xn] > BAR_CYC), len(rs)))
            tot = sum(1 for r in recs if r["T"][g, xn] > BAR_CYC)
            P("    g%d x %-3s: %s (%s); %d of %d in all" % (g, xn, ", ".join(per), ", ".join(TITLE_NAME[t] for t in TITLES), tot, len(recs)))
    be = breakevens(ctx, H)
    P("  break-evens on H, g4, x max:")
    P("    slack %d - T = %s cycles = %s %% of T and %s %% of the %d-cycle line (H is the window of the smallest margin: every window of the set clears by at least this)" % (
        BAR_CYC, fx(be["slack"], 1), fx(100 * be["slack_T"], 2), fx(100 * be["slack_line"], 2), BAR_CYC))
    if be["C"] is None:
        P("    C break-even: none below %d (T(%d) is within the bar)" % (BAR_CYC, BAR_CYC))
    else:
        P("    C break-even (bisection, Stall recomputed at each C): C* = %s cycles (x%s of C = %s)" % (fx(be["C"], 0), fx(be["C"] / be["Cp"], 1), fx(be["Cp"], 1)))
    if be["s"] is None:
        P("    beside-core break-even (approximate): none below 200000 cycles")
    else:
        P("    beside-core break-even (approximate): s* = %s cycles a line, (Y4 + s*) / Y4 = x%s (Y4 = %s)" % (
            fx(be["s"], 0), fx((be["Y4"] + be["s"]) / be["Y4"], 2), fx(be["Y4"], 1)))
    if be["x_root"] is None:
        P("    x_d break-even: T(%d) = %s < %d: no root within the formula's validity" % (X_VALID, fx(be["T_valid"], 0), BAR_CYC))
    else:
        P("    x_d break-even: root at x = %s cycles (T(%d) = %s)" % (fx(be["x_root"], 0), X_VALID, fx(be["T_valid"], 0)))
    P("")
    P("=== R10 RECOMMENDATION (not a decision) ===")
    if hs_agree:
        P("RECOMMENDATION: %s%s" % (ev["verdict"], " (INCONCLUSIVE: G lies within delta of the bar)" if ev["flag"] else ""))
        P("  by the rule of 2.8 on the heaviest phase, delta on both conditions; G - delta = %s against the bar %s and against 1." % (fx(ev["G"] - ev["delta"]), fx(ev["bar"])))
    else:
        P("RECOMMENDATION: NONE - the method is silent: the two selectors pick different windows (SELECTOR DISAGREEMENT, R3 and R6); Francesco is asked.")
        P("  the cycle-margin window says %s; the G-margin window says %s." % (ev["verdict"], evg["verdict"]))
    P("S1 G is composed from a serial profile, a sleeping shadow and a lockstep model, not measured on a running parallel machine.")
    P("S2 The baseline is the scanline machine's own serial line.")
    P("S3 An intermediate release that moves only presentation (or any part short of the g4 endpoint) will not clear the bar by itself, and that is not a failure (Q5).")
    P("S4 Cold caches, a busy beside core, the clock under two busy cores and the write side (R-BAR-WRITESIDE) are unmeasured.")
    P("The decision is Francesco's, in his words (ADR-0077).")
    return "\n".join(out) + "\n"


def run_boots(boots, res, info, harness_selftest="not run"):
    """The pipeline: preconditions, the computation, the report. Returns (exit code, text, evaluation). Raises Stop(1) if a precondition fails."""
    preconditions(boots, res)
    ctx = build_context(boots)
    Hc, Hg = heaviest(ctx["recs"])
    ev = evaluate(ctx, Hc)
    evg = evaluate(ctx, Hg)
    agree = Hc is Hg
    text = report(ctx, res, info, ev, evg, agree, harness_selftest)
    code = 0                                               # a GO is never a green exit and a NO-GO is not an error
    ev["agree"] = agree
    ev["evg"] = evg
    ev["ctx"] = ctx
    return code, text, ev


def harness_selftest_run():
    buf = io.StringIO()
    try:
        with contextlib.redirect_stdout(buf):
            L.selftest()
    except Exception as e:                                 # an assertion in the harness's own self-test
        raise Stop(1, "the harness's self-test fails: %r" % (e,))
    return buf.getvalue().strip()


def real_run(paths):
    info = load_harness()
    info += check_inputs(paths)
    if BAR_CYC != L.BAR_CYC:
        raise Stop(1, "BAR_CYC %r differs from the harness's %r" % (BAR_CYC, L.BAR_CYC))
    st = harness_selftest_run()
    boots = [L.parse(p) for p in paths]
    res = L.judge(boots)
    for b, (_n, title, _s) in zip(boots, CAPTURES):
        if b["title"] != title:
            raise Stop(1, "precondition failed: %s is attributed to %s, expected %s" % (os.path.basename(b["path"]), b["title"], title))
    return run_boots(boots, res, info, st)


# ----------------------------------------------------------------------------------------------------------------------------------
# SELF-TESTS (SPEC 7): synthetic boots in the harness's parsed shape, no capture
def syn_hist(n, bins=None, on=0, os_=0, under_mean=-10000):
    """An e line: `bins` {index: count}; the rest in the underflow bin at a point mass of under_mean."""
    bins = dict(bins or {})
    un = n - sum(bins.values()) - on
    return dict(n=n, un=un, us=-under_mean * un, on=on, os=os_, b=bins, line=0)


def syn_window(t, S, T, X=4000.0, C=6000.0, lines=1000, spans=0, stot=80.0, dtot=50.0, e=None, xd=(100, 100, 100), dC=0.0, clos=0.0, a=0.0,
               late=None, ratio=80, I=None, X3=None, C3=None):
    """One status line with closed-form answers. T is the window's T^4(max) when its e histograms are all underflow (Stall = 0);
    I is Bbar (given, or T - X - C); D is S - I (so that S = Bbar + D); `a` makes class A's cpl a above and class B's a below the window's;
    `clos` is a closure error (cycles a line over A and B) put into class A's i; `dC` is C_w's deviation; `spans` is np/n.
    Merge is 0, d_tot = d_in and s_tot = s_in, so kappa = d_tot + spans x s_tot and Bbar = I."""
    if I is None:
        I = T - X - C
    D = S - I
    kappa = dtot + spans * stot
    cplw = S + kappa
    X3 = X if X3 is None else X3
    C3 = C if C3 is None else C3
    cpls = {"A": cplw + a, "B": cplw - a, "1": cplw + X + C + dC, "3": cplw + X3 + C3}
    xs = {"A": 0.0, "B": 0.0, "1": X * lines, "3": X3 * lines}
    f, p = {}, {}
    for k in ("A", "B", "1", "3"):
        f[k] = dict(nf=50, cpl=cpls[k], lines=lines, nbv=100, xsv=xs[k], x50=0, x99=0, xmax=0, lag=0, to=0, ms=0, rd=1)
        p[k] = dict(n=lines, i=(I + (2 * clos if k == "A" else 0.0)) * lines, d=(cpls[k] - I) * lines, p=0.0, r=0.0, h=0.0, np=spans * lines, nr=0, nh=0)
    f["xd"], f["wt"], f["rl"], f["rounds"], f["dead"] = list(xd), [1, 1, 1], 0, 1, 0
    e = e or {}
    eh = {"e%d" % g: syn_hist(1000, **e.get(g, {})) for g in (1, 2, 3, 4)}
    fields = 1000
    lt = fields if late is None else late
    return {"t": t, "line": t, "text": "", "ratio": ratio, "smp": True, "fields": fields, "late": lt, "thr": "0x00000000",
            "valid": lt == fields, "temp": 0, "bar": f, "lp": p, "e": eh, "m": {}, "last": t}


def syn_boot(title, wins, sin=(80, 80, 80), din=(50, 50, 50), path=None):
    """A boot: `wins` are syn_window dicts; b['use'] holds all; b['valid'] follows the HARNESS's own definition (t >= 30 and w['valid'])."""
    stot = sin[1]
    c = dict(n=1, din=list(din), dtot=din[1], sin=list(sin), stot=stot, merge=0, d_in=din[1], d_out=0, s_in=sin[1], s_out=stot - sin[1])
    b = {"path": path or "syn-%s.log" % title, "title": title, "win": list(wins), "use": list(wins), "c": c}
    b["valid"] = [w for w in wins if w["t"] >= 30 and w["valid"]]
    b["counted"] = [w for w in wins if w["t"] >= 30]
    return b


def syn_res(boots):
    return [("%s boot %d" % (b["title"], i), {k: [] for k in ("L1", "L2", "L3", "L4", "L5", "L6", "L7")}, {}) for i, b in enumerate(boots, 1)]


def syn_set(over=None, extra=None, sin=None, n=22, fill_S=100000.0, fill_T=40000.0, sota_boots=2, spans_all=0):
    """The acceptance set: sota x 2 boots, capricorn, wb13, n windows each (t = 30, 35, ...), identical fillers. over[(title, boot, t)] = dict of
    syn_window kwargs (S, T, ...) replacing the filler; extra[(title, boot)] = extra windows appended (invalid ones for ST8)."""
    over = over or {}
    extra = extra or {}
    layout = [("sota", 0), ("sota", 1), ("capricorn", 0), ("wb13", 0)]
    if sota_boots == 1:
        layout = [("sota", 0), ("capricorn", 0), ("wb13", 0)]
    boots = []
    for title, bi in layout:
        wins = []
        for i in range(n):
            t = 30 + 5 * i
            kw = dict(S=fill_S, T=fill_T, spans=spans_all)
            kw.update(over.get((title, bi, t), {}))
            wins.append(syn_window(t, **kw))
        for kw in extra.get((title, bi), []):
            wins.append(syn_window(**kw))
        boots.append(syn_boot(title, wins, **({"sin": sin[(title, bi)]} if sin and (title, bi) in sin else {})))
    return boots, syn_res(boots)


def req(cond, msg):
    if not cond:
        raise AssertionError(msg)


def close(a, b, tol=1e-9):
    return abs(a - b) <= tol * max(1.0, abs(a), abs(b))


def run_syn(boots, res=None):
    return run_boots(boots, res or syn_res(boots), ["synthetic"], "n/a")


def want_stop(code, fn):
    try:
        fn()
    except Stop as s:
        req(s.code == code, "Stop code %d, wanted %d (%s)" % (s.code, code, s.msg))
        return s
    raise AssertionError("no Stop raised (wanted %d)" % code)


def delta_closed(S, T, extra_cycles):
    """The closed form of delta on a synthetic where only components 7 and 8 (plus the given cycle quantities) are non-zero, independent of dG."""
    G = S / T
    return sum(G - S / (T + d) for d in extra_cycles)


def tick():
    return 1507.0 / 54.0


def st1():
    """decide() at exact values and one ulp each side."""
    nx = math.nextafter
    d = decide(2.0, 0.5, 1.5)                               # G - delta == bar exactly
    req(d["verdict"] == "GO" and d["m1"] == 0.0, "G - delta == bar must be GO")
    req(decide(nx(2.0, 0.0), 0.5, 1.5)["verdict"] == "NO-GO", "one ulp below the bar must be NO-GO")
    req(decide(nx(2.0, 9.0), 0.5, 1.5)["verdict"] == "GO", "one ulp above the bar must be GO")
    d = decide(1.75, 0.75, 0.5)                             # G - delta == 1 exactly, bar < 1
    req(d["verdict"] == "NO-GO" and d["first"] and not d["second"], "G - delta == 1 must be NO-GO (strict)")
    req(decide(nx(1.75, 9.0), 0.75, 0.5)["verdict"] == "GO", "one ulp above 1 must be GO")
    req(decide(nx(1.75, 0.0), 0.75, 0.5)["verdict"] == "NO-GO", "one ulp below 1 must be NO-GO")


def st2():
    """dG(0) == 0, dG monotone, G - dG(Delta) == S / (T + Delta)."""
    boots, res = syn_set({("capricorn", 0, 100): dict(S=130000.0, T=70000.0)})
    code, text, ev = run_syn(boots, res)
    S, T = ev["S"], ev["T"]
    G = S / T
    dg = lambda d: G - S / (T + d)
    req(dg(0.0) == 0.0, "dG(0) != 0")
    req(0 < dg(10) < dg(100) < dg(1000), "dG not monotone")
    for d in (1.0, 91.9, 4410.0):
        req(close(G - dg(d), S / (T + d), 1e-12), "G - dG != S/(T+Delta)")
    # the tool's own components 7 and 8 are built from the same identity
    req(close(ev["comp"][7], G - S / (T + 64 + tick())), "c7 is not dG(64 + TICK)")
    req(close(ev["comp"][8], G - S / (T + 0.063 * T)), "c8 is not dG(0.063 T)")


def st3():
    """Synthetic GO: S = 130,000, T = 70,000; G, delta closed form, H the intended window."""
    boots, res = syn_set({("capricorn", 0, 100): dict(S=130000.0, T=70000.0)})
    code, text, ev = run_syn(boots, res)
    req(code == 0, "exit %d" % code)
    req(ev["verdict"] == "GO", "verdict %s" % ev["verdict"])
    H = ev["H"]
    req(H["title"] == "capricorn" and H["t"] == 100, "H is %s t=%d" % (H["title"], H["t"]))
    req(close(ev["G"], 130000.0 / 70000.0), "G %r" % ev["G"])
    req(close(ev["S"], 130000.0) and close(ev["T"], 70000.0), "S %r T %r" % (ev["S"], ev["T"]))
    want = delta_closed(130000.0, 70000.0, [64 + tick(), 0.063 * 70000.0])
    req(close(ev["delta"], want), "delta %r, closed form %r" % (ev["delta"], want))
    for k in (1, 2, 3, 4, 5, 6):
        req(abs(ev["comp"][k]) < 1e-9, "c%d = %r, wanted 0" % (k, ev["comp"][k]))
    req(close(ev["bar"], 130000.0 / 96450.0), "bar %r" % ev["bar"])


def st4():
    """Synthetic NO-GO: S = 130,000, T = 100,000 (G = 1.3 < b = 1.348): NO-GO, exit 0. ST4b: a clear NO-GO outside delta is not flagged."""
    boots, res = syn_set({("capricorn", 0, 100): dict(S=130000.0, T=100000.0)})
    code, text, ev = run_syn(boots, res)
    req(code == 0, "a NO-GO must exit 0, got %d" % code)
    req(ev["verdict"] == "NO-GO", "verdict %s" % ev["verdict"])
    req(close(ev["G"], 1.3) and 1.3 < ev["bar"], "G %r bar %r" % (ev["G"], ev["bar"]))
    req(not ev["first"], "condition 1 must fail")
    # SPEC 7 ST4 says "not flagged inconclusive" for this case; by 2.8 |G - b| = 0.0478 < delta = 0.0786, so it IS flagged (recorded deviation)
    req(ev["flag"] is True and "INCONCLUSIVE" in text, "|G - b| %.4f < delta %.4f: the flag of 2.8 must be raised" % (abs(ev["G"] - ev["bar"]), ev["delta"]))
    boots, res = syn_set({("capricorn", 0, 100): dict(S=130000.0, T=110000.0)})
    code, text, ev = run_syn(boots, res)
    req(code == 0 and ev["verdict"] == "NO-GO" and not ev["flag"], "a clear NO-GO outside delta must exit 0, NO-GO, not flagged")
    req("INCONCLUSIVE" not in text, "text flags INCONCLUSIVE")


def st5():
    """The second condition binds: S = 90,000 (b = 0.933), T = 85,000."""
    boots, res = syn_set({("capricorn", 0, 100): dict(S=90000.0, T=85000.0)})
    code, text, ev = run_syn(boots, res)
    req(ev["first"] and not ev["second"], "first must hold and second fail: %r %r" % (ev["first"], ev["second"]))
    req(ev["verdict"] == "NO-GO", "verdict %s" % ev["verdict"])
    req("the rule is not met on: condition 2 (G - delta > 1)" in text, "the report does not name the second condition")


def synth_delta(S, T):
    return (S / T - S / (T + 64 + tick())) + (S / T - S / (T + 0.063 * T))


def bisect(f, lo, hi):
    """Root of a decreasing f on [lo, hi] (f(lo) > 0 > f(hi))."""
    for _ in range(200):
        mid = (lo + hi) / 2
        if f(mid) > 0:
            lo = mid
        else:
            hi = mid
    return (lo + hi) / 2


def st6():
    """Boundary through the whole pipeline: T* with G - delta = b by the independent closed form; T*(1 - 1e-6) GO, T*(1 + 1e-6) NO-GO."""
    S = 130000.0
    f = lambda T: S / T - synth_delta(S, T) - S / BAR_CYC
    Ts = bisect(f, 50000.0, 96000.0)
    for T, want in ((Ts * (1 - 1e-6), "GO"), (Ts * (1 + 1e-6), "NO-GO")):
        boots, res = syn_set({("capricorn", 0, 100): dict(S=S, T=T)})
        code, text, ev = run_syn(boots, res)
        req(code == 0 and ev["verdict"] == want, "T %.3f: verdict %s, wanted %s" % (T, ev["verdict"], want))
        req(ev["H"]["t"] == 100, "H moved")


def st7():
    """The within-delta flag, and the zone [b, b + delta) where the Q1 rule says NO-GO and the as-received line GO."""
    # function level, exact values: G - b exactly delta -> not flagged (strict <), GO by the rule when the rest holds
    req(not within(2.0, 0.5, 1.5), "G - b exactly delta must not be flagged")
    req(within(2.0, 0.5000000000000001, 1.5), "G - b a hair below delta must be flagged")
    req(within(1.4, 0.5, 1.5), "G below the bar by less than delta must be flagged")
    req(decide(2.0, 0.5, 1.5)["verdict"] == "GO", "G - b == delta is GO")
    # the zone [b, b + delta): as-received GO, Q1 rule NO-GO
    req(as_received(1.75, 0.5, 1.5) and decide(1.75, 0.5, 1.5)["verdict"] == "NO-GO", "zone: as received GO, rule NO-GO")
    req(not as_received(1.4, 0.1, 1.5), "below the bar: as received NO-GO")
    # pipeline level on the synthetic: delta_stat = c7 only (tiny), delta = c7 + c8
    S = 130000.0
    ds = lambda T: S / T - S / (T + 64 + tick())
    dd = lambda T: synth_delta(S, T)
    cases = []
    # (a) b < G < b + delta_stat : flagged, NO-GO (G - delta < b)
    Ta = bisect(lambda T: S / T - S / BAR_CYC - 0.5 * ds(T), 50000.0, BAR_CYC)
    cases.append(("a", Ta, True, "NO-GO", True))
    # (b) b + delta_stat < G < b + delta : flagged, NO-GO
    Tb = bisect(lambda T: S / T - S / BAR_CYC - 0.5 * (ds(T) + dd(T)), 50000.0, BAR_CYC)
    cases.append(("b", Tb, True, "NO-GO", True))
    # (c) G - b a little above delta : GO, not flagged
    Tc = bisect(lambda T: S / T - S / BAR_CYC - 1.05 * dd(T), 50000.0, BAR_CYC)
    cases.append(("c", Tc, False, "GO", False))
    for nm, T, flag, verdict, _x in cases:
        boots, res = syn_set({("capricorn", 0, 100): dict(S=S, T=T)})
        code, text, ev = run_syn(boots, res)
        req(ev["flag"] == flag, "case %s: flag %r, wanted %r (G-b %.6f delta %.6f)" % (nm, ev["flag"], flag, ev["G"] - ev["bar"], ev["delta"]))
        req(ev["verdict"] == verdict, "case %s: verdict %s, wanted %s" % (nm, ev["verdict"], verdict))
        req(("INCONCLUSIVE" in text) == flag, "case %s: INCONCLUSIVE text" % nm)
        if nm in ("a", "b"):
            req(ev["recd"] is True, "case %s: the as-received line must say GO in the zone" % nm)
            req("AS RECEIVED (R0533 Q4, delta on the second condition only): GO" in text, "case %s: the as-received line is not printed as GO" % nm)
        if nm == "c":
            req(ev["recd"] is True, "case c: as received GO")


def st8():
    """Validity: a window with late != fields and one with t = 25, each extreme, are not read; H is the valid one."""
    ext = dict(S=130000.0, T=120000.0)
    extra = {("capricorn", 0): [dict(t=500, late=999, **ext), dict(t=25, **ext)]}
    boots, res = syn_set({("capricorn", 0, 100): dict(S=130000.0, T=80000.0)}, extra=extra)
    code, text, ev = run_syn(boots, res)
    req(code == 0 and ev["H"]["t"] == 100, "H is t=%d (the invalid windows were read?)" % ev["H"]["t"])
    ts = [r["t"] for r in ev["ctx"]["by_rec_title"]["capricorn"]]
    req(500 not in ts and 25 not in ts, "an invalid window is in the records")
    req(len(ev["ctx"]["recs"]) == 22 * 4, "record count %d" % len(ev["ctx"]["recs"]))


def st9():
    """The selectors: cycles pick one window, the G margin another -> SELECTOR DISAGREEMENT; the cycles pick is H."""
    boots, res = syn_set({("sota", 0, 60): dict(S=100000.0, T=94000.0), ("capricorn", 0, 60): dict(S=60000.0, T=93000.0), ("wb13", 0, 60): dict(S=100000.0, T=50000.0)})
    code, text, ev = run_syn(boots, res)
    req(code == 0, "exit %d" % code)
    req(ev["H"]["title"] == "sota" and ev["H"]["t"] == 60, "H is %s t=%d (the cycles pick is sota t=60)" % (ev["H"]["title"], ev["H"]["t"]))
    req(not ev["agree"], "the selectors must disagree")
    req(ev["evg"]["H"]["title"] == "capricorn", "the G-margin pick is capricorn")
    req("SELECTOR DISAGREEMENT" in text, "text lacks SELECTOR DISAGREEMENT")
    req("RECOMMENDATION: NONE" in text, "the recommendation must say the method is silent")
    # and a tie goes to the smaller t, then the earlier capture
    boots, res = syn_set({("capricorn", 0, 60): dict(S=100000.0, T=90000.0), ("capricorn", 0, 40): dict(S=100000.0, T=90000.0)})
    code, text, ev = run_syn(boots, res)
    req(ev["H"]["t"] == 40, "tie: smaller t first")


def st10():
    """Components in isolation, one input perturbed at a time (+ the combination)."""
    S, T = 130000.0, 70000.0
    G = S / T
    dG = lambda d: G - S / (T + d)
    base = {("capricorn", 0, 100): dict(S=S, T=T)}
    c7c8 = dG(64 + tick()) + dG(0.063 * T)

    def go(over, **kw):
        boots, res = syn_set(over, **kw)
        return run_syn(boots, res)[2]

    # c1: the second sota boot has B +1 % (rho on the matched windows; H in capricorn)
    over = dict(base)
    for t in range(30, 140, 5):
        over[("sota", 1, t)] = dict(S=100000.0, T=40000.0, I=(40000.0 - 10000.0) * 1.01)
    ev = go(over)
    ga, gb = 100000.0 / 40000.0, 100000.0 / 40300.0
    rho = abs(ga - gb) / ((ga + gb) / 2)
    req(abs(ev["comp"][1] - rho * G) < 1e-4, "c1 %r, closed form %r" % (ev["comp"][1], rho * G))
    for k in (2, 3, 4, 5, 6):
        req(abs(ev["comp"][k]) < 1e-9, "c1 case: c%d = %r" % (k, ev["comp"][k]))
    # c2: class A against B in one capricorn window (a = 500: S_A = S + a, S_B = S - a, same T)
    over = dict(base)
    over[("capricorn", 0, 100)] = dict(S=S, T=T, a=500.0)
    ev = go(over)
    req(abs(ev["comp"][2] - 500.0 / T) < 1e-9, "c2 %r, closed form %r" % (ev["comp"][2], 500.0 / T))
    req(abs(ev["comp"][1]) < 1e-9 and abs(ev["comp"][3]) < 1e-9, "c2 case: c1/c3 not 0")
    # c3: C_w alternating +-100 over an even number of windows (population sd = 100; the sample sd is larger)
    over = {("capricorn", 0, 30 + 5 * i): dict(S=100000.0, T=40000.0, dC=100.0 if i % 2 == 0 else -100.0) for i in range(22)}
    over[("capricorn", 0, 100)] = dict(S=S, T=T, dC=100.0 if (100 - 30) // 5 % 2 == 0 else -100.0)
    ev = go(over)
    req(abs(ev["comp"][3] - dG(200.0)) < 1e-6, "c3 %r, closed form dG(200) %r" % (ev["comp"][3], dG(200.0)))
    req(abs(ev["comp"][2]) < 1e-9 and abs(ev["comp"][4]) < 1e-9, "c3 case: c2/c4 not 0")
    # c4 and the stall: e4 holds half its mass at bin 64 (e = +64); x_d p50 = 300 ticks, max = 400 ticks; C = 6000
    e4 = {4: dict(bins={64: 500})}
    xd = (300, 300, 400)
    stall = lambda xt: 0.5 * max(0.0, 64 + xt * tick() - 6000.0)
    I = 30000.0
    Tm = I + 4000.0 + 6000.0 + stall(400)
    Tp = I + 4000.0 + 6000.0 + stall(300)
    over = {("capricorn", 0, 100): dict(S=S, T=0, I=I, e=e4, xd=xd)}
    # a window whose e4 has a stall; fillers keep underflow-only histograms, so the pooled C is unchanged (C = 6000 in every window)
    ev = go(over)
    req(close(ev["T"], Tm), "stall case: T %r, closed form %r" % (ev["T"], Tm))
    req(abs(ev["comp"][4] - abs(S / Tp - S / Tm)) < 1e-9, "c4 %r, closed form %r" % (ev["comp"][4], abs(S / Tp - S / Tm)))
    req(ev["comp"][4] > 1e-4, "c4 must be non-zero here")
    # g1 differs from g4 in this case (M11): e1 has no stall, e4 does
    req(ev["H"]["T"][1, "max"] < ev["H"]["T"][4, "max"] - 1.0, "g1 and g4 must differ in the stall case")
    # c5: s_in 70/80/90 with 6 spans a line: dG(20 x 6)
    sin = {("capricorn", 0): (70, 80, 90)}
    over = {k: dict(v, spans=6) for k, v in base.items()}
    ev = go(over, sin=sin, spans_all=6)
    req(abs(ev["comp"][5] - dG(120.0)) < 1e-6, "c5 %r, closed form dG(120) %r" % (ev["comp"][5], dG(120.0)))
    req(abs(ev["comp"][4]) < 1e-9 and abs(ev["comp"][6]) < 1e-9, "c5 case: c4/c6 not 0")
    # c6: a 50-cycle closure error in one filler window (eps is the maximum over ALL valid windows)
    over = dict(base)
    over[("wb13", 0, 50)] = dict(S=100000.0, T=40000.0, clos=50.0)
    ev = go(over)
    eps = ev["ctx"]["eps"]
    req(abs(eps - 50.0) < 1e-6, "eps %r, wanted 50" % eps)
    req(abs(ev["comp"][6] - dG(50.0)) < 1e-6, "c6 %r, closed form dG(50) %r" % (ev["comp"][6], dG(50.0)))
    req(abs(ev["comp"][1]) < 1e-9 and abs(ev["comp"][3]) < 1e-9, "c6 case: c1/c3 not 0")
    # the combination: c3 (+-100), c5 (70/80/90 x 6 spans) and c6 (a closure error) together: delta is the linear sum, not the quadrature
    over = {("capricorn", 0, 30 + 5 * i): dict(S=100000.0, T=40000.0, dC=100.0 if i % 2 == 0 else -100.0, spans=6) for i in range(22)}
    over[("capricorn", 0, 100)] = dict(S=S, T=T, dC=100.0 if (100 - 30) // 5 % 2 == 0 else -100.0, spans=6)
    over[("wb13", 0, 50)] = dict(S=100000.0, T=40000.0, clos=50.0)
    ev = go(over, sin=sin, spans_all=6)
    eps = ev["ctx"]["eps"]
    lin = dG(200.0) + dG(120.0) + dG(eps) + c7c8
    req(abs(ev["delta"] - lin) < 1e-6, "combined delta %r, linear closed form %r" % (ev["delta"], lin))
    quad = math.sqrt(dG(200.0) ** 2 + dG(120.0) ** 2 + dG(eps) ** 2 + dG(64 + tick()) ** 2) + dG(0.063 * T)
    req(abs(lin - quad) > 1e-4, "the combination must separate the linear sum from the quadrature")


def st11():
    """State of the Art with one boot only: exit 1 (component 1 is undefined)."""
    boots, res = syn_set(sota_boots=1)
    want_stop(1, lambda: run_syn(boots, res))
    boots, res = syn_set()
    res[0][1]["L3"].append("closure fails")
    want_stop(1, lambda: run_syn(boots, res))


def st12():
    """The hash check: a file with one byte changed -> exit 3, no verdict; the harness's hash likewise."""
    with tempfile.TemporaryDirectory() as d:
        names = ["a.log", "b.log"]
        paths = []
        for i, nm in enumerate(names):
            p = os.path.join(d, nm)
            with open(p, "wb") as f:
                f.write(("capture %d\n" % i).encode() * 20)
            paths.append(p)
        exp = [(nm, "x", sha256_file(p)) for nm, p in zip(names, paths)]
        lines = check_inputs(paths, exp)
        req(len(lines) == 2 and all("OK" in l for l in lines), "unchanged files must pass")
        with open(paths[1], "r+b") as f:
            f.seek(7)
            c = f.read(1)
            f.seek(7)
            f.write(bytes([c[0] ^ 1]))
        s = want_stop(3, lambda: check_inputs(paths, exp))
        req("HASH MISMATCH" in s.msg, "message")
        want_stop(2, lambda: check_inputs(paths[::-1], exp))
    want_stop(3, lambda: load_harness(sha="0" * 64))
    want_stop(3, lambda: load_harness(gsha="0" * 64))
    load_harness()                                         # restore the module after the failed attempts


def st13():
    """Determinism: the report of ST3 twice, byte-identical."""
    t1 = run_syn(*syn_set({("capricorn", 0, 100): dict(S=130000.0, T=70000.0)}))[1]
    t2 = run_syn(*syn_set({("capricorn", 0, 100): dict(S=130000.0, T=70000.0)}))[1]
    req(t1 == t2 and len(t1) > 1000, "the two reports differ")
    req("/home" not in t1 and "tmp" not in t1, "an absolute path in the report")


def st14():
    """The report never carries a decision; it ends with the RECOMMENDATION block and S1-S4."""
    for S, T in ((130000.0, 70000.0), (130000.0, 100000.0)):
        text = run_syn(*syn_set({("capricorn", 0, 100): dict(S=S, T=T)}))[1]
        req("DECISION" not in text, "the word DECISION appears")
        i = text.index("=== R10 RECOMMENDATION")
        tail = text[i:]
        req("RECOMMENDATION: " in tail, "no RECOMMENDATION line")
        j = [tail.index("S%d " % k) for k in (1, 2, 3, 4)]
        req(j == sorted(j) and tail.index("RECOMMENDATION: ") < j[0], "S1-S4 out of order")
        req(text.rstrip().endswith("The decision is Francesco's, in his words (ADR-0077)."), "the report must end with the decision sentence")
        for hd in ("R1 HEADER", "R2 PER-WINDOW", "R3 THE HEAVIEST", "R4 THE STATISTIC", "R5 DELTA", "R6 THE RULE", "R7 BESIDE", "R8 ROBUSTNESS", "R9 CONTEXT", "R10 RECOMMENDATION"):
            req(("=== " + hd) in text, "section %s missing" % hd)


def st15():
    """The as-received line and the variants/break-evens are printed (R6, R8, R9); V8 and V9 are the delta = 0 and delta = margin rows."""
    text = run_syn(*syn_set({("capricorn", 0, 100): dict(S=130000.0, T=70000.0)}))[1]
    for v in ("V0", "V1", "V2", "V3", "V4", "V5", "V6", "V7", "V8", "V9"):
        req("  %s " % v in text, "variant %s missing" % v)
    req("AS RECEIVED" in text and "C break-even" in text and "beside-core break-even" in text and "x_d break-even" in text, "R6/R9 lines missing")


TESTS = [("ST1", st1), ("ST2", st2), ("ST3", st3), ("ST4", st4), ("ST5", st5), ("ST6", st6), ("ST7", st7), ("ST8", st8), ("ST9", st9), ("ST10", st10),
         ("ST11", st11), ("ST12", st12), ("ST13", st13), ("ST14", st14), ("ST15", st15)]


def selftest():
    """Runs the harness's own self-test and ST1-ST15 (all of them, whatever fails). Returns the number failed."""
    print("harness: %s" % harness_selftest_run())
    failed = 0
    for name, fn in TESTS:
        try:
            fn()
            print("%s PASS" % name)
        except (AssertionError, Stop) as e:
            failed += 1
            print("%s FAIL: %s" % (name, e.msg if isinstance(e, Stop) else e))
        except Exception as e:                             # a crash is a failure, with its type
            failed += 1
            print("%s FAIL: %s: %s" % (name, type(e).__name__, e))
    print("self-test: %d of %d failed" % (failed, len(TESTS)))
    return failed


def main(argv):
    args = argv[1:]
    try:
        if args == ["--selftest"]:
            load_harness()
            return 1 if selftest() else 0
        if len(args) != 4 or any(a.startswith("-") for a in args):
            sys.stderr.write(__doc__)
            return 2
        code, text, _ev = real_run(args)
        sys.stdout.write(text)
        return code
    except Stop as s:
        sys.stderr.write("%s: %s\n" % (TOOL, s.msg))
        return s.code


if __name__ == "__main__":
    sys.exit(main(sys.argv))
