#!/usr/bin/env python3
"""R0537 (specs/line_profile.md 6.4-6.6, 7.1) - THE SITTING'S PASS RULE L1-L7, the recorded tables and the predictions Y1-Y3, from the
K-LP captures (one or more boots of one or more titles; a boot is attributed to its title by the banner's disk=).

    python3 -I -B lprof_sitting_rule.py [--preview] logs/r0537_*.log
    python3 -I -B lprof_sitting_rule.py --selftest

L3 is the AMENDED rule (Francesco, 2026-10-10, "L3: a"; ADR-0076 D9 annotation; docs/gate4_board_sitting.md 4.3-4.4): evaluated over the four
classes summed per window, tolerance 0.2 %; the per-class errors are printed with no tolerance. The rule was changed after the data that failed
the original per-class form was seen.

Validity only, pre-declared (spec 6.5): L1 release, L2 R0536's instrument is sound, L3 closure, L4 coverage and bookkeeping, L5 at least 20
valid windows (t >= 30 s), L6 the calibration, L7 the grammar. Everything else is RECORDED, NOT JUDGED: per boot and window the classes'
lines and cpl, the profile's D, I, P, R, H means and the spans per line, B uncorrected and corrected, the share D'/(I + D') per class, the
OFF classes' e histograms (four groupings), the marginals, the used record sizes, the ON-minus-OFF difference of B beside the same boot's
cpl difference; the predictions Y1-Y3 marked confirmed or falsified with their numbers (a falsified one is a finding for Francesco, not a
failed sitting). No threshold on D, B, e or G.

--preview prints, clearly labelled "R0537's reading, not the decision", what R0538's formula (spec 7.2) gives from the same numbers. It is
arithmetic on printed data; R0538 decides, with delta and r re-read.

A damaged capture (spec 6.5, L7): if the grammar check fails, the windows from the first failing line on are dropped (they do not count
toward L5 and are not recorded); the windows before it stay.

Exit 0 if L1-L7 hold in every boot, 1 if one fails, 2 on usage.
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TICK_CYC = 1507.0 / 54.0                 # core cycles per 54 MHz counter tick (x_d, w_t are in ticks; 1.507 GHz, G0 2.4)
BAR_CYC = 96450.0                        # the real-time PAL line in core cycles (G0 2.4; Francesco's Q4 rule, R0533)
ORDER = [("rt-%s" % d, "1", str(c)) for c in (1, 2, 3) for d in ("mon", "spin", "dmb", "sev")] + \
        [("ping-mon", "1", "1"), ("ping-spin", "1", "1"), ("star-mon", "2", "12"), ("star-spin", "2", "12"),
         ("star-mon", "3", "123"), ("star-spin", "3", "123")]
B2 = re.compile(r"^\[BAR\] A (\S+) k=([123]) w=([123]+) n=(\d+) min=(\d+) p50=(\d+) p99=(\d+) max=(\d+) xd50=(\d+) xd99=(\d+) xdmax=(\d+) "
                r"chk=(\d+|-) to=(\d+)$")
ONF = ["nf", "cpl", "lines", "nbv", "xsv", "x50", "x99", "xmax", "lag", "to", "ms", "rd"]
CSF = ["n", "i", "d", "p", "r", "h", "np", "nr", "nh"]
CL = ("A", "B", "1", "3")
OFF = ("A", "B")
ELINE = re.compile(r"^\[LP\] t=(\d+)s (e[1-4]) n=(\d+) u=(\d+)/(\d+) o=(\d+)/(\d+) b=(\S+)$")
MLINE = re.compile(r"^\[LP\] t=(\d+)s (m[bd]) n=(\d+) o=(\d+) b=(\S+)$")
CAL = re.compile(r"^\[LP\] cal n=(\d+) d_in=(\d+)/(\d+)/(\d+) d_tot=(\d+) s_in=(\d+)/(\d+)/(\d+) s_tot=(\d+) merge=(\d+)$")
BEGIN = "[LP] begin elo=-8192 esh=7 enb=192 msh=11 mnb=64 groups=4"
E_LO, E_SH, E_NB = 8192, 7, 192


def num(x):
    return None if x == "-" else int(x)


def bins(txt):
    return {} if txt == "-" else {int(a): int(b) for a, b in (p.split(":") for p in txt.split(","))}


def parse(path):
    raw = open(path, "rb").read().decode("utf-8", errors="replace")
    lines = [l.rstrip("\r") for l in raw.split("\n")]
    banners = [i for i, l in enumerate(lines) if l.startswith("=== Aminds IMAGE:")]
    start = banners[-1] if banners else 0
    body = [(i + 1, l) for i, l in enumerate(lines) if i >= start]
    b = {"path": path, "banner": lines[start] if banners else "", "body": body, "smp": [], "bar": [], "cal": [], "begin": [], "win": []}
    m = re.search(r"disk=(.*?)\]", b["banner"])
    b["disk"] = m.group(1) if m else "?"
    b["title"] = {"State of the Art (Spaceballs).adf": "sota", "Capricorn One (Cydonia).adf": "capricorn", "Wb13_1.adf": "wb13"}.get(b["disk"], b["disk"])
    elines, mlines = {}, {}
    for n, l in body:
        if l.startswith("[SMP] "):
            b["smp"].append(l)
        elif l.startswith("[BAR]"):
            b["bar"].append(l)
        elif l.startswith("[LP] cal"):
            b["cal"].append(l)
        elif l.startswith("[LP] begin"):
            b["begin"].append(l)
        else:
            me = ELINE.match(l)
            if me:
                t, k = int(me.group(1)), me.group(2)
                elines.setdefault(t, {})[k] = dict(n=int(me.group(3)), un=int(me.group(4)), us=int(me.group(5)), on=int(me.group(6)),
                                                   os=int(me.group(7)), b=bins(me.group(8)), line=n)
                continue
            mm = MLINE.match(l)
            if mm:
                t, k = int(mm.group(1)), mm.group(2)
                mlines.setdefault(t, {})[k] = dict(n=int(mm.group(3)), o=int(mm.group(4)), b=bins(mm.group(5)), line=n)
                continue
            ms = re.match(r"^\[R0449 KS\] t=(\d+)s ", l)
            if ms:
                b["win"].append(parse_status(n, l, int(ms.group(1))))
    for w in b["win"]:
        w["e"] = elines.get(w["t"], {})
        w["m"] = mlines.get(w["t"], {})
        w["last"] = max([v["line"] for v in list(w["e"].values()) + list(w["m"].values())] + [w["line"]])
    return b


def parse_status(n, l, t):
    w = {"line": n, "t": t, "text": l}
    m = re.search(r" ratio=(\d+)", l)
    w["ratio"] = int(m.group(1)) if m else None
    w["smp"] = re.search(r" smp=3/3 ", l) is not None
    m = re.search(r" aw: fields=(\d+)", l)
    ml = re.search(r" late=(\d+)", l)
    mt = re.search(r" throttled=(0x[0-9A-Fa-f]{8})", l)
    w["fields"], w["late"], w["thr"] = (int(m.group(1)) if m else None, int(ml.group(1)) if ml else None, mt.group(1) if mt else None)
    w["valid"] = w["fields"] is not None and w["late"] == w["fields"] and w["thr"] == "0x00000000"
    m = re.search(r" temp_mC=(\d+)", l)
    w["temp"] = int(m.group(1)) if m else None
    w["bar"] = None
    m = re.search(r" bar: A=(\S+) B=(\S+) 1=(\S+) 3=(\S+) xd=(\S+) wt=(\S+) rl=(\d+)/(\d+) dead=0x([0-7])", l)
    if m:
        f = {}
        for k, g in (("A", 1), ("B", 2), ("1", 3), ("3", 4)):
            f[k] = dict(zip(ONF, [num(x) for x in m.group(g).split("/")]))
        f["xd"] = [int(x) for x in m.group(5).split("/")]
        f["wt"] = [int(x) for x in m.group(6).split("/")]
        f["rl"], f["rounds"], f["dead"] = int(m.group(7)), int(m.group(8)), int(m.group(9), 16)
        w["bar"] = f
    w["lp"] = None
    m = re.search(r" lp: A=(\S+) B=(\S+) 1=(\S+) 3=(\S+) rec=(\d+)/(\d+)/(\d+)/(\d+) ro=(\d+) pr=(\d+) neg=(\d+) bad=(\d+)", l)
    if m:
        f = {}
        for k, g in (("A", 1), ("B", 2), ("1", 3), ("3", 4)):
            f[k] = dict(zip(CSF, [int(x) for x in m.group(g).split("/")]))
        f["rec"] = [int(m.group(i)) for i in (5, 6, 7, 8)]
        f["ro"], f["pr"], f["neg"], f["bad"] = (int(m.group(i)) for i in (9, 10, 11, 12))
        w["lp"] = f
    return w


def cal_of(b):
    m = CAL.match(b["cal"][0]) if len(b["cal"]) >= 1 else None
    if not m:
        return None
    v = [int(x) for x in m.groups()]
    return dict(n=v[0], din=v[1:4], dtot=v[4], sin=v[5:8], stot=v[8], merge=v[9], d_in=v[2], d_out=v[4] - v[2], s_in=v[6], s_out=v[8] - v[6])


def csum(w, ks):
    s = {f: 0 for f in CSF}
    for k in ks:
        for f in CSF:
            s[f] += w["lp"][k][f]
    return s


def means(s, c):
    """The means per line of a pooled class sum s under calibration c."""
    n = s["n"]
    sp = (s["np"] + s["nr"] + s["nh"]) / n
    I, Dr, P, R, H = (s[k] / n for k in ("i", "d", "p", "r", "h"))
    B_unc = I - P - R - H
    return dict(n=n, I=I, Draw=Dr, D=Dr - c["d_in"], P=P, R=R, H=H, Pc=(s["p"] - s["np"] * c["s_in"]) / n, Rc=(s["r"] - s["nr"] * c["s_in"]) / n,
                Hc=(s["h"] - s["nh"] * c["s_in"]) / n, npn=s["np"] / n, nrn=s["nr"] / n, nhn=s["nh"] / n, spans=sp, B_unc=B_unc,
                B=B_unc - c["d_out"] - sp * c["s_out"], share=s["d"] / (s["i"] + s["d"]))


def pool_hist(w):
    """The OFF classes' e histograms of a window -> {g: dict(n, un, on, os, b)} or None."""
    if len(w["e"]) != 4:
        return None
    return {g: w["e"]["e%d" % g] for g in (1, 2, 3, 4)}


def frac(h, lo_idx):
    """(count in bins >= lo_idx + overflow) / n of an e line."""
    return (sum(c for i, c in h["b"].items() if i >= lo_idx) + h["on"]) / h["n"] if h["n"] else float("nan")


def stall(h, x, C):
    """Spec 7.2: (1/n_e) * [ sum_bins count * max(0, e_b + x - C) + (overflow: sum e + o * (x - C)) ], the underflow bin 0."""
    s = 0.0
    for i, c in h["b"].items():
        eb = -E_LO + 128 * i + 64
        v = eb + x - C
        if v > 0:
            s += c * v
    s += h["os"] + h["on"] * (x - C)
    return s / h["n"] if h["n"] else float("nan")


def quantile(h, q):
    """Bin-midpoint quantile of an e line (None if it falls in the underflow or overflow bin)."""
    target = q * h["n"]
    acc = h["un"]
    if acc >= target:
        return None
    for i in sorted(h["b"]):
        acc += h["b"][i]
        if acc >= target:
            return -E_LO + 128 * i + 64
    return None


# ----------------------------------------------------------------------------------------------------------------------------------
def grammar(b):
    r = subprocess.run(["bash", os.path.join(HERE, "check_log_grammar.sh"), b["path"]], capture_output=True, text=True)
    first = None
    for l in r.stdout.splitlines():
        m = re.match(r"^\s*\[FAIL\] line (\d+):", l)
        if m:
            first = int(m.group(1))
            break
    return r.returncode, (r.stdout.strip().splitlines() or ["rc %d" % r.returncode])[-1 if r.returncode == 0 else 0], first


def l3_window(f, p):
    """L3 as AMENDED by Francesco 2026-10-10 ("L3: a", ADR-0076 D9 annotation): the closure |sum I + sum D' - cpl x lines| is evaluated over the
    FOUR CLASSES SUMMED per valid window, tolerance 0.2 % kept. The per-class relative errors are returned and recorded, with NO tolerance.
    Returns (summed relative error, {class: relative error}). A class with nf == 0 or no cpl is left out of both sides."""
    per = {}
    tot = ref_tot = 0.0
    for k in CL:
        if f[k]["nf"] and f[k]["nf"] > 0 and f[k]["cpl"] is not None:
            ref = f[k]["cpl"] * f[k]["lines"]
            got = p[k]["i"] + p[k]["d"]
            per[k] = abs(got - ref) / ref if ref else float("inf")
            tot += got - ref
            ref_tot += ref
    return (abs(tot) / ref_tot if ref_tot else float("inf")), per


L3_TOL = 0.002


def judge(boots):
    res = []
    for bi, b in enumerate(boots, 1):
        tag = "%s boot %d" % (b["title"], bi)
        why = {k: [] for k in ("L1", "L2", "L3", "L4", "L5", "L6", "L7")}
        ev = {k: [] for k in why}
        # L7 first: it fixes the windows that count
        rc, line, first = grammar(b)
        if rc != 0:
            why["L7"].append("check_log_grammar.sh fails: %s" % line)
        else:
            ev["L7"].append(line.strip())
        b["use"] = [w for w in b["win"] if first is None or w["last"] < first]
        b["dropped"] = [w["t"] for w in b["win"] if w not in b["use"]]
        for tok in ("kickstart=yes", "smp=on", "smp-bar=on", "line-profile=on"):
            if tok not in b["banner"]:
                why["L7"].append("the banner lacks '%s'" % tok)
        # L1
        U = b["use"]
        if not U or any(not w["smp"] for U_ in (U,) for w in U_):
            why["L1"].append("a status line without smp=3/3 (or none)")
        if any("WARNING smp:" in l for _, l in b["body"]) or any(l.startswith("[SMP] FATAL") for l in b["smp"]) or any("no arrival" in l for l in b["smp"]):
            why["L1"].append("a WARNING smp:, a [SMP] FATAL or a no-arrival line")
        arr = [l for l in b["smp"] if re.match(r"^\[SMP\] core [123]: arrived ", l)]
        if len(arr) != 3:
            why["L1"].append("%d [SMP] core lines 'arrived' (want 3)" % len(arr))
        ev["L1"].append("%d status lines, all smp=3/3; %d [SMP] core lines arrived (arr_us %s)" % (
            len(U), len(arr), "/".join(re.search(r"arr_us=(\d+)", l).group(1) for l in arr)))
        # L2: R0536's P2, P3, P4 unchanged, and the per-window part
        b1 = [l for l in b["bar"] if l.startswith("[BAR] A id ")]
        b2 = [B2.match(l) for l in b["bar"] if B2.match(l)]
        voids = [l for l in b["bar"] if " void reason=" in l]
        b5 = [l for l in b["bar"] if l.startswith("[BAR] B begin ")]
        if len(b1) != 1:
            why["L2"].append("%d id lines" % len(b1))
        if [(m.group(1), m.group(2), m.group(3)) for m in b2] != ORDER:
            why["L2"].append("the variant lines are not the eighteen of R0536's spec 3.3 in order")
        if voids:
            why["L2"].append("void line(s): %s" % voids[0])
        for m in b2:
            n_, mn, p50, p99, mx, x50, x99, xmx, to = (int(m.group(i)) for i in (4, 5, 6, 7, 8, 9, 10, 11, 13))
            if n_ != 65536 or not (mn <= p50 <= p99 <= mx) or not (x50 <= x99 <= xmx) or to != 0:
                why["L2"].append("%s w=%s: n=%d min/p50/p99/max %d/%d/%d/%d xd %d/%d/%d to=%d" % (m.group(1), m.group(3), n_, mn, p50, p99, mx, x50, x99, xmx, to))
            if m.group(12) != "-" and int(m.group(12)) != 0:
                why["L2"].append("%s w=%s chk=%s" % (m.group(1), m.group(3), m.group(12)))
        if sum(1 for m in b2 if m.group(12) != "-") != 16:
            why["L2"].append("%d lines with a chk number (want 16)" % sum(1 for m in b2 if m.group(12) != "-"))
        if len(b5) != 1 or "workers=0x7 " not in b5[0]:
            why["L2"].append("the B5 line is %s (want one, workers=0x7)" % b5)
        W = [w for w in U if w["t"] >= 30]
        V = [w for w in W if w["valid"]]
        b["valid"] = V
        b["counted"] = W
        ms_tot = rd_tot = 0
        for w in V:
            f = w["bar"]
            if f is None or w["lp"] is None:
                why["L2"].append("t=%ds: no bar or lp field" % w["t"]); continue
            for k in ("1", "3"):
                c = f[k]
                ms_tot += c["ms"]; rd_tot += c["rd"]
                if c["to"] != 0 or c["ms"] * 100 > c["rd"]:
                    why["L2"].append("t=%ds: class %s to=%d ms=%d rd=%d" % (w["t"], k, c["to"], c["ms"], c["rd"]))
            if f["dead"] != 0 or f["rounds"] == 0 or any(f[k]["nf"] < 40 for k in CL):
                why["L2"].append("t=%ds: dead=0x%X rounds=%d nf=%s" % (w["t"], f["dead"], f["rounds"], [f[k]["nf"] for k in CL]))
        ev["L2"].append("%d B2 lines, chk=0 on %d, to=0; %d valid windows: to=0, dead=0x0, ms=%d against rd=%d" % (
            len(b2), sum(1 for m in b2 if m.group(12) != "-"), len(V), ms_tot, rd_tot))
        # L3, L4
        worst = (0.0, None)
        worst_pc = (0.0, None, None)
        npc = 0
        bad_max = 0
        for w in U:
            if w["lp"] is not None:
                bad_max = max(bad_max, w["lp"]["bad"])
        if bad_max != 0:
            why["L4"].append("bad rose to %d" % bad_max)
        ud = []
        for w in V:
            f, p = w["bar"], w["lp"]
            if f is None or p is None:
                continue
            rel, per = l3_window(f, p)
            if rel > worst[0]:
                worst = (rel, w["t"])
            if rel > L3_TOL:
                why["L3"].append("t=%ds: four classes summed, |sum I + sum D' - cpl x lines| = %.4f of it" % (w["t"], rel))
            for k, e in per.items():
                npc += 1
                if e > worst_pc[0]:
                    worst_pc = (e, w["t"], k)
            sn = sum(p[k]["n"] for k in CL)
            sl = sum(f[k]["lines"] for k in CL)
            if sn + p["ro"] != sl:
                why["L4"].append("t=%ds: sum n %d + ro %d != sum lines %d" % (w["t"], sn, p["ro"], sl))
            u = sn - p["pr"]
            ud.append(u - p["ro"])
            if not (p["ro"] - 1 <= u <= p["ro"] + 1):
                why["L4"].append("t=%ds: u = %d outside ro %d +- 1" % (w["t"], u, p["ro"]))
            if p["neg"] != 0:
                why["L4"].append("t=%ds: neg=%d" % (w["t"], p["neg"]))
            if p["ro"] >= 2:
                why["L4"].append("t=%ds: ro=%d (read by hand)" % (w["t"], p["ro"]))
        ev["L3"].append("summed over the four classes (amended rule, tolerance %.1e): worst relative closure error over %d valid windows: %.2e (window t=%s)" % (
            L3_TOL, len(V), worst[0], worst[1]))
        ev["L3"].append("recorded, NO tolerance: worst per-class error over %d class-windows: %.2e (window t=%s, class %s)" % (npc, worst_pc[0], worst_pc[1], worst_pc[2]))
        ev["L4"].append("sum n + ro = sum lines in all %d valid windows; u - ro in {%s}; neg=0, bad max %d over %d status lines; ro total %d" % (
            len(V), ",".join(str(x) for x in sorted(set(ud))), bad_max, len(U), sum(w["lp"]["ro"] for w in V if w["lp"])))
        # L5
        if len(V) < 20:
            why["L5"].append("%d valid windows of %d with t >= 30 s (want >= 20)" % (len(V), len(W)))
        ev["L5"].append("%d of %d windows with t >= 30 s valid (late == fields, throttled=0x0); dropped by L7: %s" % (len(V), len(W), b["dropped"] or "none"))
        # L6
        c = cal_of(b)
        b["c"] = c
        if len(b["cal"]) != 1 or len(b["begin"]) != 1 or c is None:
            why["L6"].append("%d cal and %d begin lines (want 1 and 1)" % (len(b["cal"]), len(b["begin"])))
        else:
            for nm, tri in (("d_in", c["din"]), ("s_in", c["sin"])):
                if not (tri[0] > 0 and tri[2] <= 2 * tri[0]):
                    why["L6"].append("%s %s: min > 0 and max <= 2 x min does not hold" % (nm, "/".join(map(str, tri))))
            if c["dtot"] < c["d_in"] or c["stot"] < c["s_in"] or c["merge"] <= 0:
                why["L6"].append("d_tot %d >= d_in %d, s_tot %d >= s_in %d, merge > 0 does not hold" % (c["dtot"], c["d_in"], c["stot"], c["s_in"]))
            if b["begin"][0] != BEGIN:
                why["L6"].append("the begin line differs from the specification's")
            ev["L6"].append("d_in %s d_tot %d s_in %s s_tot %d merge %d; begin line equal" % ("/".join(map(str, c["din"])), c["dtot"], "/".join(map(str, c["sin"])), c["stot"], c["merge"]))
        res.append((tag, why, ev))
    return res


# ----------------------------------------------------------------------------------------------------------------------------------
def fmt(x, p=1):
    return "-" if x is None else ("%.*f" % (p, x))


def recorded(boots):
    print("=== RECORDED, NOT JUDGED ===")
    for bi, b in enumerate(boots, 1):
        c = b["c"]
        if c is None:
            continue
        print()
        print("--- boot %d: %s (%s) -- calibration: d_in %s d_tot %d s_in %s s_tot %d merge %d -> d_out %d, s_out %d" % (
            bi, b["title"], os.path.basename(b["path"]), "/".join(map(str, c["din"])), c["dtot"], "/".join(map(str, c["sin"])), c["stot"], c["merge"], c["d_out"], c["s_out"]))
        print("per window (t >= 5; * = not counted: t < 30 or invalid). OFF = classes A+B pooled. Means per line in core cycles.")
        print("  %4s %1s %5s | lines A/B/1/3 | cpl A/B/1/3 | OFF: Dbar  Ibar  Pbar  Rbar  Hbar  np/n  nr/n  nh/n  Bunc  Bcorr  share | share A/B/1/3 | Bcorr A/B/1/3" % ("t", "v", "ratio"))
        for w in b["use"]:
            f, p = w["bar"], w["lp"]
            if f is None or p is None:
                print("  %4d  (no bar or lp field)" % w["t"]); continue
            mk = " " if (w["valid"] and w["t"] >= 30) else "*"
            off = means(csum(w, OFF), c)
            cls = {k: means(csum(w, (k,)), c) for k in CL}
            print("  %4d%s%1s %5s | %s | %s | %6.0f %6.0f %5.0f %5.0f %4.0f %5.2f %5.2f %5.2f %6.0f %6.0f %5.1f%% | %s | %s" % (
                w["t"], mk, "y" if w["valid"] else "n", w["ratio"], "/".join(str(f[k]["lines"]) for k in CL), "/".join(str(f[k]["cpl"]) for k in CL),
                off["D"], off["I"], off["Pc"], off["Rc"], off["Hc"], off["npn"], off["nrn"], off["nhn"], off["B_unc"], off["B"], 100 * off["share"],
                "/".join("%.1f%%" % (100 * cls[k]["share"]) for k in CL), "/".join("%.0f" % cls[k]["B"] for k in CL)))
        V = b["valid"]
        if V:
            S = {k: {f: sum(w["lp"][k][f] for w in V) for f in CSF} for k in CL}
            off = {f: S["A"][f] + S["B"][f] for f in CSF}
            mo = means(off, c)
            print("pooled over the %d valid windows t >= 30: OFF n=%d  Dbar %.0f  Ibar %.0f  Pbar %.1f  Rbar %.1f  Hbar %.1f  np/n %.3f  nr/n %.3f  nh/n %.3f  Bunc %.0f  Bcorr %.0f  share D'/(I+D') %.2f%%" % (
                len(V), mo["n"], mo["D"], mo["I"], mo["Pc"], mo["Rc"], mo["Hc"], mo["npn"], mo["nrn"], mo["nhn"], mo["B_unc"], mo["B"], 100 * mo["share"]))
            print("  per class pooled: " + "  ".join("%s: n=%d share %.2f%% Bcorr %.0f Dbar %.0f" % (
                k, S[k]["n"], 100 * means(S[k], c)["share"], means(S[k], c)["B"], means(S[k], c)["D"]) for k in CL))
            shs = [means(csum(w, OFF), c)["share"] for w in V]
            print("  OFF share D'/(I+D') per window: min %.2f%%  max %.2f%%" % (100 * min(shs), 100 * max(shs)))
            rec = [w["lp"]["rec"] for w in V]
            nl = sum(sum(w["lp"][k]["n"] for k in CL) + w["lp"]["ro"] for w in V)
            print("  record sizes (rec = sum entries / sum words / max entries / max words): mean entries/line %.2f, words/line %.2f; max entries %d, max words %d (all %d status lines: max %d / %d)" % (
                sum(r[0] for r in rec) / nl, sum(r[1] for r in rec) / nl,
                max(r[2] for r in rec), max(r[3] for r in rec), len(b["use"]), max(w["lp"]["rec"][2] for w in b["use"] if w["lp"]), max(w["lp"]["rec"][3] for w in b["use"] if w["lp"])))
            print("  ro total %d  pr total %d  neg %d  bad %d" % (sum(w["lp"]["ro"] for w in V), sum(w["lp"]["pr"] for w in V), sum(w["lp"]["neg"] for w in V), max(w["lp"]["bad"] for w in V)))
            # histograms
            print("  e histograms, OFF classes pooled over the valid windows (bin midpoints; u = below -8192, o = at or above +16384):")
            for g in (1, 2, 3, 4):
                H = {"n": 0, "un": 0, "on": 0, "os": 0, "us": 0, "b": {}}
                for w in V:
                    h = w["e"].get("e%d" % g)
                    if not h:
                        continue
                    H["n"] += h["n"]; H["un"] += h["un"]; H["on"] += h["on"]; H["os"] += h["os"]; H["us"] += h["us"]
                    for i, cnt in h["b"].items():
                        H["b"][i] = H["b"].get(i, 0) + cnt
                qs = [quantile(H, q) for q in (0.5, 0.9, 0.99, 0.999)]
                print("    e%d: n=%d  u %.2f%%  o %.3f%%  e>=0: %.3f%%  e>=-384 (Y2): %.3f%%  quantiles p50/p90/p99/p99.9: %s" % (
                    g, H["n"], 100 * H["un"] / H["n"], 100 * H["on"] / H["n"], 100 * frac(H, 64), 100 * frac(H, 61), "/".join("<-8192" if q is None else str(q) for q in qs)))
            mbn = mdn = 0
            mb, md = {}, {}
            for w in V:
                for nm, acc in (("mb", mb), ("md", md)):
                    h = w["m"].get(nm)
                    if h:
                        for i, cnt in h["b"].items():
                            acc[i] = acc.get(i, 0) + cnt
                        acc["o"] = acc.get("o", 0) + h["o"]
            for nm, acc in (("mb", mb), ("md", md)):
                tot = sum(acc.values())
                cum, q = 0, {}
                for i in sorted(k for k in acc if k != "o"):
                    cum += acc[i]
                    for qq in (0.5, 0.99):
                        if qq not in q and cum >= qq * tot:
                            q[qq] = (i + 0.5) * 2048
                print("  %s marginal: n=%d overflow %d  p50 %s  p99 %s (bin midpoints, 2048-cycle bins)" % (nm, tot, acc.get("o", 0), fmt(q.get(0.5), 0), fmt(q.get(0.99), 0)))


def pooled_class(boots_sel, ks):
    """-> (sums over the valid counted windows of the boots, the calibration of the first boot)."""
    S = {f: 0 for f in CSF}
    for b in boots_sel:
        for w in b["valid"]:
            for k in ks:
                for f in CSF:
                    S[f] += w["lp"][k][f]
    return S


def predictions(boots):
    print()
    print("=== PREDICTIONS (spec 6.6) - recorded; a falsified one is a finding for Francesco ===")
    sota = [b for b in boots if b["title"] == "sota" and b.get("c")]
    for title in ("sota", "capricorn", "wb13"):
        bs = [b for b in boots if b["title"] == title and b.get("c")]
        if not bs:
            continue
        mark = "(decisive title)" if title == "sota" else "(recorded for comparison; the prediction is State of the Art's)"
        # Y1
        parts = []
        S = {f: 0 for f in CSF}
        for b in bs:
            s = pooled_class([b], OFF)
            parts.append("%.2f%%" % (100 * s["d"] / (s["i"] + s["d"])))
            for f in CSF:
                S[f] += s[f]
        y1 = 100 * S["d"] / (S["i"] + S["d"])
        print("  %s %s Y1 D'/(I+D') over the OFF classes, 20-40%%: boots %s, pooled %.2f%% -> %s" % (title, mark, " / ".join(parts), y1, "confirmed" if 20 <= y1 <= 40 else "falsified"))
        # Y2
        fr = []
        n_tot = k_tot = 0
        for b in bs:
            n_b = k_b = 0
            for w in b["valid"]:
                h = w["e"].get("e1")
                if h:
                    n_b += h["n"]; k_b += sum(cn for i, cn in h["b"].items() if i >= 61) + h["on"]
            fr.append("%.3f%%" % (100 * k_b / n_b))
            n_tot += n_b; k_tot += k_b
        y2 = 100 * k_tot / n_tot
        print("  %s %s Y2 fraction of OFF lines with e1 + 400 > 0 (bins >= 61 plus overflow), < 5%%: boots %s, pooled %.3f%% -> %s" % (title, mark, " / ".join(fr), y2, "confirmed" if y2 < 5 else "falsified"))
        # Y3
        for b in bs:
            c = b["c"]
            sOFF = pooled_class([b], OFF)
            s1 = pooled_class([b], ("1",))
            mo, m1 = means(sOFF, c), means(s1, c)
            cpl_off = (sOFF["i"] + sOFF["d"]) / sOFF["n"]
            cpl_1 = (s1["i"] + s1["d"]) / s1["n"]
            # from the bar fields' own cpl x lines (independent of the profile), pooled the same way
            ref = {k: sum(w["bar"][k]["cpl"] * w["bar"][k]["lines"] for w in b["valid"]) / sum(w["bar"][k]["lines"] for w in b["valid"]) for k in ("A", "B", "1")}
            cpl_off_bar = (sum(w["bar"][k]["cpl"] * w["bar"][k]["lines"] for w in b["valid"] for k in OFF) / sum(w["bar"][k]["lines"] for w in b["valid"] for k in OFF))
            dcpl = ref["1"] - cpl_off_bar
            dB = m1["B"] - mo["B"]
            dD = m1["D"] - mo["D"]
            ok = abs(dB - dcpl) <= 300 and abs(dD) <= 150
            print("  %s %s Y3 (%s): class 1 minus OFF: Bcorr %+.1f, cpl %+.1f (= X/line + C_1 of the same boot), |dB - dcpl| = %.1f (<= 300), Dbar %+.1f (|.| <= 150) -> %s" % (
                title, mark, os.path.basename(b["path"]), dB, dcpl, abs(dB - dcpl), dD, "confirmed" if ok else "falsified"))
    if len(sota) >= 2:
        # the two State of the Art boots' spread
        rows = []
        for b in sota:
            mo = means(pooled_class([b], OFF), b["c"])
            sOFF = pooled_class([b], OFF)
            rows.append((os.path.basename(b["path"]), (sOFF["i"] + sOFF["d"]) / sOFF["n"], mo["D"], mo["B"], 100 * mo["share"], len(b["valid"])))
        print("  the State of the Art boots side by side (pooled valid windows): " + "; ".join("%s cpl %.1f Dbar %.0f Bcorr %.0f share %.2f%% (%d windows)" % r for r in rows))


# ----------------------------------------------------------------------------------------------------------------------------------
def window_rows(b, Cp, xbar):
    """The preview's per-window quantities for the valid windows of a boot, C and Xbar given (pooled by the caller)."""
    c = b["c"]
    per = []
    for w in b["valid"]:
        f = w["bar"]
        lines_o = f["A"]["lines"] + f["B"]["lines"]
        cplw = (f["A"]["cpl"] * f["A"]["lines"] + f["B"]["cpl"] * f["B"]["lines"]) / lines_o
        mo = means(csum(w, OFF), c)
        nf = f["A"]["nf"] + f["B"]["nf"]
        kappa = c["dtot"] + mo["spans"] * c["stot"] + c["merge"] / (lines_o / nf)
        S = cplw - kappa
        xd = [v * TICK_CYC for v in f["xd"]]
        h = pool_hist(w)
        if h is None:
            continue
        Y = {1: mo["D"], 2: mo["D"] + mo["Pc"], 3: mo["D"] + mo["Pc"] + mo["Rc"], 4: mo["D"] + mo["Pc"] + mo["Rc"] + mo["Hc"]}
        unm = {1: mo["Pc"] + mo["Rc"] + mo["Hc"], 2: mo["Rc"] + mo["Hc"], 3: mo["Hc"], 4: 0.0}
        T, G, Tu, rho, ez = {}, {}, {}, {}, {}
        for g in (1, 2, 3, 4):
            ez[g] = frac(h[g], 64)
            for xi, xn in enumerate(("p50", "p99", "max")):
                T[g, xn] = mo["B"] + xbar + Cp + stall(h[g], xd[xi], Cp)
                G[g, xn] = S / T[g, xn]
                Tu[g, xn] = mo["B"] + unm[g] + xbar + Cp + stall_shift(h[g], xd[xi], Cp, unm[g])
            rho[g] = Y[g] / T[g, "p99"]
        per.append(dict(t=w["t"], n=mo["n"], S=S, cplw=cplw, kappa=kappa, B=mo["B"], D=mo["D"], Y=Y, T=T, G=G, Tu=Tu, rho=rho, xd=xd, ez=ez, share=mo["share"]))
    return per


def preview(boots):
    print()
    print("=== R0537's reading, not the decision: what R0538's formula (spec 7.2) gives from these numbers ===")
    print("T^g(x) = Bbar + Xbar + C + Stall^g(x); G^g = S / T^g; S = cpl_OFF - kappa; the bar is T <= %d (the real-time line, G0 2.4; 100/r = S/%d)." % (BAR_CYC, BAR_CYC))
    print("Bbar: OFF classes, corrected. Xbar = xsv_1/lines_1 and C = cpl_1 - cpl_OFF - Xbar, class 1 (k = 1), C pooled over the group's valid windows;")
    print("x = the window's own x_d p50 / p99 / max (ticks x %.3f). Stall uses each window's own e histogram. Groupings g = 1..4 as the spec." % TICK_CYC)
    print("'uT' adds, for g < 4, the mean of the spans that stay on core 0 (the spec's B excludes P, R, H for every g: SPEC 7.2); it is the caveat, not the spec.")
    ok = [b for b in boots if b.get("c") and b["valid"]]
    groups = [("boot %d: %s (%s)" % (i, b["title"], os.path.basename(b["path"])), [b]) for i, b in enumerate(boots, 1) if b in ok]
    for title in ("sota", "capricorn", "wb13"):
        bs = [b for b in ok if b["title"] == title]
        if len(bs) > 1:
            groups.append(("title %s, %d boots pooled" % (title, len(bs)), bs))
    out = {}
    for label, bs in groups:
        lines_off = sum(w["bar"][k]["lines"] for b in bs for w in b["valid"] for k in OFF)
        cpl_off = sum(w["bar"][k]["cpl"] * w["bar"][k]["lines"] for b in bs for w in b["valid"] for k in OFF) / lines_off
        lines_1 = sum(w["bar"]["1"]["lines"] for b in bs for w in b["valid"])
        cpl_1 = sum(w["bar"]["1"]["cpl"] * w["bar"]["1"]["lines"] for b in bs for w in b["valid"]) / lines_1
        xbar = sum(w["bar"]["1"]["xsv"] for b in bs for w in b["valid"]) / lines_1
        xb_nbv = sum(w["bar"]["1"]["xsv"] for b in bs for w in b["valid"]) / sum(w["bar"]["1"]["nbv"] for b in bs for w in b["valid"])
        Cp = cpl_1 - cpl_off - xbar
        per = []
        for b in bs:
            per += window_rows(b, Cp, xbar)
        N = sum(p["n"] for p in per)
        wm = lambda fn: sum(p["n"] * fn(p) for p in per) / N
        print()
        print("--- %s: %d valid windows t >= 30 --" % (label, len(per)))
        print("    cpl_OFF %.0f  kappa %.0f  S %.0f  => 100/r = S/%d = %.3f ; Bbar %.0f  Dbar %.0f  Xbar(xsv/lines) %.0f (per boundary %.0f)  C %.0f  x_d p50/p99/max (window mean) %.0f/%.0f/%.0f cycles (max of windows: %.0f)" % (
            wm(lambda p: p["cplw"]), wm(lambda p: p["kappa"]), wm(lambda p: p["S"]), BAR_CYC, wm(lambda p: p["S"]) / BAR_CYC, wm(lambda p: p["B"]), wm(lambda p: p["D"]),
            xbar, xb_nbv, Cp, wm(lambda p: p["xd"][0]), wm(lambda p: p["xd"][1]), wm(lambda p: p["xd"][2]), max(p["xd"][2] for p in per)))
        print("    Denise share D'/(I+D') OFF: pooled %.2f%%, per-window min/max %.2f%%/%.2f%%" % (100 * wm(lambda p: p["share"]), 100 * min(p["share"] for p in per), 100 * max(p["share"] for p in per)))
        print("    pooled (line-weighted mean of the windows):  g    Ybar  rho(p99) | T / G at x = p50 | p99 | max | uT(p99) | frac e>=0")
        for g in (1, 2, 3, 4):
            cells = ["%6.0f / %.3f" % (wm(lambda p: p["T"][g, xn]), wm(lambda p: p["S"]) / wm(lambda p: p["T"][g, xn])) for xn in ("p50", "p99", "max")]
            print("                                                 %d  %6.0f   %5.3f | %s | %s | %s | %6.0f | %6.2f%%" % (
                g, wm(lambda p: p["Y"][g]), wm(lambda p: p["rho"][g]), cells[0], cells[1], cells[2], wm(lambda p: p["Tu"][g, "p99"]), 100 * wm(lambda p: p["ez"][g])))
        for lab, key, k_ in (("heaviest window by S (the unprofiled line)", lambda p: p["S"], 1), ("heaviest window by T^4(p99)", lambda p: p["T"][4, "p99"], 1), ("the 5 heaviest windows by S (a ~25 s phase)", lambda p: p["S"], 5)):
            top = sorted(per, key=key, reverse=True)[:k_]
            Nt = sum(p["n"] for p in top)
            wt = lambda fn: sum(p["n"] * fn(p) for p in top) / Nt
            print("    %s: t=%s, cpl_OFF %.0f, S %.0f, 100/r %.3f, Bbar %.0f, Dbar %.0f; T / G (p50 | p99 | max):" % (
                lab, ",".join(str(p["t"]) for p in top), wt(lambda p: p["cplw"]), wt(lambda p: p["S"]), wt(lambda p: p["S"]) / BAR_CYC, wt(lambda p: p["B"]), wt(lambda p: p["D"])))
            for g in (1, 2, 3, 4):
                cells = ["%6.0f / %.3f" % (wt(lambda p: p["T"][g, xn]), wt(lambda p: p["S"]) / wt(lambda p: p["T"][g, xn])) for xn in ("p50", "p99", "max")]
                print("        g%d  Ybar %6.0f rho(p99) %.3f   %s | %s | %s   uT(p99) %.0f" % (g, wt(lambda p: p["Y"][g]), wt(lambda p: p["rho"][g]), cells[0], cells[1], cells[2], wt(lambda p: p["Tu"][g, "p99"])))
        for g in (1, 4):
            for xn in ("p50", "p99", "max"):
                over = [p["t"] for p in per if p["T"][g, xn] > BAR_CYC]
                print("    windows with T^%d(%s) > %d: %d of %d%s;  max over windows %.0f" % (g, xn, BAR_CYC, len(over), len(per), (" at t=" + ",".join(map(str, over[:8]))) if over else "", max(p["T"][g, xn] for p in per)))
        print("    windows with rho^g(p99) >= 1: " + "; ".join("g%d: %d (max %.3f)" % (g, sum(1 for p in per if p["rho"][g] >= 1), max(p["rho"][g] for p in per)) for g in (1, 2, 3, 4)))
        out[label] = per
    return out


def stall_shift(h, x, C, shift):
    """The same stall with the unmoved spans' mean `shift` subtracted from every e (the caveat variant): e - shift + x - C = e + x - (C + shift)."""
    return stall(h, x, C + shift)


def selftest():
    """The amended L3 can fail and can pass for the right reasons (R0537 Gate 5). Synthetic windows, no capture."""
    def win(ref, got):
        f = {k: {"nf": 50, "cpl": float(ref[k]), "lines": 1} for k in CL}
        p = {k: {"i": float(got[k]), "d": 0.0} for k in CL}
        return f, p
    base = {"A": 1e8, "B": 1e8, "1": 1e8, "3": 1e8}
    n = 0
    # (1) exact: passes, per-class zero
    r, pc = l3_window(*win(base, base)); assert r == 0 and all(v == 0 for v in pc.values()); n += 1
    # (2) per-class deviations of 0.25 % that cancel in the sum (the real State of the Art shape): the sum closes, the per-class errors exceed 0.2 % and are only recorded
    got = {"A": 1e8 * 0.9975, "B": 1e8 * 1.0025, "1": 1e8 * 1.0025, "3": 1e8 * 0.9975}
    r, pc = l3_window(*win(base, got)); assert r <= L3_TOL and max(pc.values()) > L3_TOL; n += 1
    # (3) time lost from two classes that does not cancel (1 % of each = 0.5 % of the window): the sum fails
    got = dict(base); got["A"] = 1e8 * 0.99; got["B"] = 1e8 * 0.99
    r, pc = l3_window(*win(base, got)); assert r > L3_TOL; n += 1
    # (4) a double-counted class (+1 % of one class = 0.25 % of the window): fails
    got = dict(base); got["3"] = 1e8 * 1.01
    r, pc = l3_window(*win(base, got)); assert r > L3_TOL; n += 1
    # (5) just inside and just outside the tolerance on the sum (one class off by 4 x the window fraction)
    got = dict(base); got["A"] = 1e8 * (1 - 4 * 0.0019)
    r, pc = l3_window(*win(base, got)); assert r < L3_TOL; n += 1
    got["A"] = 1e8 * (1 - 4 * 0.0021)
    r, pc = l3_window(*win(base, got)); assert r > L3_TOL; n += 1
    # (6) a class with nf == 0 is left out of both sides
    f, p = win(base, base); f["1"]["nf"] = 0; p["1"]["i"] = 5e7
    r, pc = l3_window(f, p); assert r == 0 and "1" not in pc; n += 1
    print("selftest: %d amended-L3 cases pass" % n)


def main():
    args = sys.argv[1:]
    if "--selftest" in args:
        selftest()
        sys.exit(0)
    do_preview = "--preview" in args
    files = [a for a in args if a != "--preview"]
    if not files or not all(os.path.isfile(p) for p in files):
        print(__doc__)
        sys.exit(2)
    boots = [parse(p) for p in files]
    res = judge(boots)
    allok = True
    names = {"L1": "release", "L2": "the barrier instrument is sound", "L3": "closure", "L4": "coverage and bookkeeping", "L5": "windows", "L6": "calibration", "L7": "grammar"}
    for tag, why, ev in res:
        print("--- %s" % tag)
        for k in ("L1", "L2", "L3", "L4", "L5", "L6", "L7"):
            ok = not why[k]
            allok = allok and ok
            print("  %s %s (%s)%s" % (k, "HOLDS" if ok else "FAILS", names[k], "" if ok else ": " + "; ".join(why[k][:6])))
            for e in ev[k]:
                print("      " + e)
    print()
    print("OVERALL: %s" % ("L1-L7 hold in every boot" if allok else "at least one rule fails"))
    print()
    recorded(boots)
    predictions(boots)
    if do_preview:
        preview(boots)
    sys.exit(0 if allok else 1)


if __name__ == "__main__":
    main()
