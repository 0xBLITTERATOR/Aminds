#!/usr/bin/env python3
"""R0539 (specs/smp_flip.md 6.4-6.6; ADR-0078 D6, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo") - THE SITTING'S PASS RULE.

    python3 -I -B flip_sitting_rule.py CAPTURE CAPTURE CAPTURE CAPTURE      the four captures of the S F F S sitting, any order
    python3 -I -B flip_sitting_rule.py --selftest                           the cases of spec 6.5 (the rule against synthetic captures)

The four captures: each capture's role is read from ITS BANNER ("=== Aminds IMAGE: r0539-bench-s|-f [... disk=<name>] ==="), not from its
file name; the title from disk=. Per title two captures (one S, one F), windows aligned by t.

Validity V1-V6 (D6.6) is evaluated first. V1 every capture is complete to its stop time (State of the Art t=180s, Capricorn One t=205s) and
passes check_flip_grammar.sh; V2 each F capture: banner ' smp=on' with no smp-fault-test / smp-bar / line-profile token, exactly one G6 line,
' smp=3/3' on every status line, no WARNING and no FATAL; V3 each S capture: no 'smp=' token and no '[SMP]' line; V4 throttled=0x00000000 on
every status line of all four; V5 (firmware, armstub) is Francesco's to state, printed and not judged; V6 the two images of a title have equal
disk=. What a failed V means (D6.6, C2): a hang, a FATAL, a WARNING, or a missing core0-fp=ok on an F boot is a STOP WITH A FINDING (an empty
capture, or one that ends at marker 3 with no marker 4, are R-C0-EL3FP's two silent signatures) and is never repeated; capture damage on an S
capture, a wrong diskette or image name, a non-zero throttled make an INVALID boot, repeated; n(H) < 5 is UNDETERMINED, not repeated.

The tier (6.4). A window is valid when 30 <= t <= stop, 'pmu:' is present (pmu=void marks a window without counters), fields > 0 and
throttled = 0, in both captures of the title. cpf = cyc/fields, ipf = inst/fields, bpf = brmis/fields, lpf = l1d/fields. H = the valid
windows with ratio_S < 100. A RUN is a maximal sequence of H whose t rises by 5; a BLOCK is a run of 3-5 windows (the run itself) or each
sliding set of 5 of a longer run; runs of 1-2 windows give no block (their windows stay in H as a whole). For H as a whole and for every
block, with its own statistics:
    dR = median(ratio_F - ratio_S)           dC, dI, dL = median(100 * (x_F / x_S - 1)) for cpf, ipf, lpf
    dcyc = median(cpf_F - cpf_S)   dm = median(bpf_F - bpf_S)   tau = 0.005 * median(cpf_S)
    adverse = dR < -1.0 or dC > 2.0;   tier1 = |dR| <= 1.0 and |dC| <= 2.0
    covered = |dI| <= 0.5 and |dL| <= 1.0 and (dm >= 0 ? 10 dm - tau <= dcyc <= 20 dm + tau : 20 dm - tau <= dcyc <= 10 dm + tau)
    unit tier = 1 if tier1; 3 if adverse and not covered; else 2.     title tier = the worst unit.    outcome = the worst title.
The arithmetic is EXACT (fractions.Fraction): the values on a threshold are inside it (non-strict comparisons), with no floating-point residue
(4080/4000 - 1 times 100 is 2.0000000000000018 in floats, and +2.0 % must be tier 1).

Exit code: 0 valid and tier 1; 10 tier 2; 11 tier 3; 12 undetermined (n(H) < 5); 20 STOP with a finding; 21 invalid boot (repeat); 2 usage.
Tier 2 prints "R0539's reading, not the decision": the session never accepts it. --selftest: 0 all cases pass, 1 a case fails.
"""
import os
import re
import subprocess
import sys
import tempfile
from fractions import Fraction

HERE = os.path.dirname(os.path.abspath(__file__))
GRAMMAR = os.path.join(HERE, "check_flip_grammar.sh")
STOPS = {"State of the Art": 180, "Capricorn One": 205}
WARM = 30
MINRUN, BLOCK = 3, 5
BANNER = re.compile(r"^=== Aminds IMAGE: (\S+) \[([^\]]*)\]")
G6 = re.compile(r"^\[SMP\] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=[0-9]+/[0-9]+/[0-9]+$")
STATUS = re.compile(r"^\[R0449 KS\] t=(\d+)s ")
RESEARCH = ("smp-fault-test=on", "smp-bar=on", "line-profile=on")
F1 = Fraction(1)


# ---------------------------------------------------------------------------------------------------------------- parsing
def title_of(disk):
    for k in STOPS:
        if k.lower() in disk.lower():
            return k
    return None


def parse_capture(path):
    """-> dict: banners, name, config tokens, disk, status windows (all lines), g6 count, smp lines, warnings, markers"""
    raw = open(path, "rb").read().decode("utf-8", errors="replace")
    lines = [l.rstrip("\r") for l in raw.split("\n")]
    cap = {"path": path, "banners": [], "name": None, "toks": [], "disk": None, "status": [], "g6": 0, "smp_lines": 0, "warn": 0, "fatal": 0,
           "m3": False, "m4": False, "m5": False, "nlines": len(lines), "t_dups": 0}
    seen_t = set()
    for l in lines:
        m = BANNER.match(l)
        if m:
            cap["banners"].append(m.group(1))
            if cap["name"] is None:
                cap["name"] = m.group(1)
                cfg = m.group(2)
                md = re.search(r"(?:^| )disk=(.*)$", cfg)
                cap["disk"] = md.group(1) if md else None
                cap["toks"] = (cfg[:md.start()] if md else cfg).split()
            continue
        if cap["name"] is None:
            continue
        if l.startswith("[BOOT] 3 "):
            cap["m3"] = True
        if l.startswith("[BOOT] 4 "):
            cap["m4"] = True
        if l.startswith("[BOOT] 5 "):
            cap["m5"] = True
        if l.startswith("[SMP] "):
            cap["smp_lines"] += 1
            if G6.match(l):
                cap["g6"] += 1
            if "FATAL" in l:
                cap["fatal"] += 1
        if "WARNING" in l:
            cap["warn"] += 1
        ms = STATUS.match(l)
        if ms:
            t = int(ms.group(1))
            if t in seen_t:
                cap["t_dups"] += 1
            seen_t.add(t)
            cap["status"].append((t, l))
    return cap


def window_of(line):
    """-> dict of the numbers of a status line, or None when a field is absent; 'pmu' False for pmu=void"""
    g = lambda k: re.search(r"\b" + k + r"=(\d+)", line)
    r = g("ratio")
    f = re.search(r"aw: fields=(\d+)", line)
    th = re.search(r"throttled=0x([0-9a-fA-F]+)", line)
    pm = re.search(r"pmu: inst=(\d+) cyc=(\d+) brmis=(\d+) brpred=(\d+) l1d=(\d+)", line)
    tm = re.search(r"temp_mC=(\d+)", line)
    w = {"ratio": int(r.group(1)) if r else None, "fields": int(f.group(1)) if f else None,
         "throttled": int(th.group(1), 16) if th else None, "pmu": bool(pm), "temp": int(tm.group(1)) if tm else None,
         "smp33": " smp=3/3 " in line + " "}
    if pm:
        w.update(inst=int(pm.group(1)), cyc=int(pm.group(2)), brmis=int(pm.group(3)), brpred=int(pm.group(4)), l1d=int(pm.group(5)))
    return w


def _status_ok(line):
    """a status line carries every field the rule reads (a byte lost inside one is capture damage, not a window to skip)"""
    return (re.search(r"\bratio=\d+", line) and (re.search(r"pmu: inst=\d+ cyc=\d+ brmis=\d+ brpred=\d+ l1d=\d+", line) or " pmu=void" in line)
            and re.search(r"aw: fields=\d+", line) and re.search(r"throttled=0x[0-9a-fA-F]+", line) and re.search(r"temp_mC=\d+", line)) is not None


def windows_of(cap, stop):
    """the VALID windows of one capture: {t: window}; 30 <= t <= stop, pmu present, fields > 0, throttled = 0"""
    out = {}
    for t, l in cap["status"]:
        w = window_of(l)
        if not (WARM <= t <= stop):
            continue
        if w["ratio"] is None or not w["pmu"] or not w["fields"] or w["throttled"] != 0:
            continue
        out[t] = w
    return out


# ---------------------------------------------------------------------------------------------------------------- statistics
def median(xs):
    xs = sorted(xs)
    n = len(xs)
    if n == 0:
        return None
    return xs[n // 2] if n % 2 else (xs[n // 2 - 1] + xs[n // 2]) / 2


def cpf(w, k):
    return Fraction(w[k], w["fields"])


def stats(S, F, ts, ratio_cast=Fraction):
    """the statistics of one unit: windows ts (sorted), S and F window dicts"""
    dR = median([ratio_cast(F[t]["ratio"]) - ratio_cast(S[t]["ratio"]) for t in ts])
    rel = lambda k: median([100 * (cpf(F[t], k) / cpf(S[t], k) - 1) for t in ts])
    dC, dI, dL = rel("cyc"), rel("inst"), rel("l1d")
    dcyc = median([cpf(F[t], "cyc") - cpf(S[t], "cyc") for t in ts])
    dm = median([cpf(F[t], "brmis") - cpf(S[t], "brmis") for t in ts])
    tau = Fraction(5, 1000) * median([cpf(S[t], "cyc") for t in ts])
    return {"dR": dR, "dC": dC, "dI": dI, "dL": dL, "dcyc": dcyc, "dm": dm, "tau": tau, "n": len(ts)}


def unit_tier(s):
    """-> (tier, adverse, covered)"""
    tier1 = abs(s["dR"]) <= 1 and abs(s["dC"]) <= 2
    adverse = s["dR"] < -1 or s["dC"] > 2
    dm, dcyc, tau = s["dm"], s["dcyc"], s["tau"]
    band = (10 * dm - tau <= dcyc <= 20 * dm + tau) if dm >= 0 else (20 * dm - tau <= dcyc <= 10 * dm + tau)
    covered = abs(s["dI"]) <= Fraction(1, 2) and abs(s["dL"]) <= 1 and band
    if tier1:
        return 1, adverse, covered
    return (3 if adverse and not covered else 2), adverse, covered


def runs_of(H):
    """maximal sequences of H whose t rises by 5"""
    runs, cur = [], []
    for t in H:
        if cur and t - cur[-1] != 5:
            runs.append(cur)
            cur = []
        cur.append(t)
    if cur:
        runs.append(cur)
    return runs


def blocks_of(H, minrun=MINRUN, block=BLOCK):
    out = []
    for r in runs_of(H):
        if len(r) < minrun:
            continue
        if len(r) <= block:
            out.append(r)
        else:
            out.extend(r[i:i + block] for i in range(len(r) - block + 1))
    return out


def judge_title(S, F, minn=5, blocks_on=True, worst_of="max"):
    """-> dict: H, n, units [(label, ts, stats, tier, adverse, covered)], tier, undetermined"""
    common = sorted(t for t in S if t in F)
    H = [t for t in common if S[t]["ratio"] < 100]
    res = {"common": common, "H": H, "n": len(H), "units": [], "tier": None, "undetermined": len(H) < minn}
    if not H:
        return res
    units = [("H", H)]
    if blocks_on:
        units += [("block t=%d..%d" % (b[0], b[-1]), b) for b in blocks_of(H)]
    for label, ts in units:
        s = stats(S, F, ts)
        tier, adv, cov = unit_tier(s)
        res["units"].append((label, ts, s, tier, adv, cov))
    tiers = [u[3] for u in res["units"]]
    res["tier"] = max(tiers) if worst_of == "max" else (min(tiers) if worst_of == "min" else tiers[0])
    return res


def fl(x, nd=3):
    return "%.*f" % (nd, float(x))


# ---------------------------------------------------------------------------------------------------------------- the sitting
def run_grammar(path):
    r = subprocess.run(["bash", GRAMMAR, path], capture_output=True, text=True)
    return r.returncode == 0, (r.stdout + r.stderr).strip()


def evaluate(paths, out=print, grammar=True):
    """-> exit code"""
    caps = [parse_capture(p) for p in paths]
    stops_ = {}
    notes, stop_f, invalid = [], [], []
    # roles and titles from the banners
    roles = {}
    for c in caps:
        if c["name"] is None:
            stop_f.append("%s: no banner at all - an EMPTY capture (R-C0-EL3FP trap 1 on an F boot, or capture damage)" % c["path"])
            c["role"] = None
            continue
        c["role"] = "S" if c["name"].endswith("-bench-s") else ("F" if c["name"].endswith("-bench-f") else None)
        if c["name"] not in ("r0539-bench-s", "r0539-bench-f"):
            invalid.append("%s: image name %r is neither r0539-bench-s nor r0539-bench-f (a wrong image)" % (c["path"], c["name"]))
        c["title"] = title_of(c["disk"] or "")
        if c["title"] is None:
            invalid.append("%s: disk=%r is neither State of the Art nor Capricorn One (a wrong diskette)" % (c["path"], c["disk"]))
        if len(c["banners"]) != 1:
            invalid.append("%s: %d banners (the capture must hold exactly one boot)" % (c["path"], len(c["banners"])))
    out("=== R0539 sitting rule: %d capture(s) ===" % len(caps))
    # --- V1 .. V6
    byt = {}
    for c in caps:
        if c.get("role") and c.get("title"):
            byt.setdefault(c["title"], {}).setdefault(c["role"], []).append(c)
    for t in STOPS:
        for r in ("S", "F"):
            n = len(byt.get(t, {}).get(r, []))
            if n != 1:
                invalid.append("title %s arm %s: %d capture(s), want exactly 1" % (t, r, n))
    V = {}
    # V1
    v1 = []
    for c in caps:
        if c.get("role") is None or c.get("title") is None:
            continue
        stop = STOPS[c["title"]]
        last = max([t for t, _ in c["status"]], default=None)
        complete = last is not None and last >= stop
        if grammar:
            ok, msg = run_grammar(c["path"])
            if not ok:
                (stop_f if c["role"] == "F" and (c["fatal"] or c["warn"]) else invalid).append("V1 %s: the grammar check fails: %s" % (c["path"], msg.split("\n")[0][:120]))
                v1.append(c["path"])
        bad_st = [t for t, l in c["status"] if not _status_ok(l)]
        if bad_st:
            invalid.append("V1 %s: %d status line(s) lack a mandatory field (ratio, pmu: or pmu=void, aw: fields, throttled, temp_mC): first t=%d - a lost byte; the boot is repeated, not repaired" % (c["path"], len(bad_st), bad_st[0]))
            v1.append(c["path"])
        if c["t_dups"]:
            invalid.append("V1 %s: %d duplicate status line(s) (t repeated)" % (c["path"], c["t_dups"])); v1.append(c["path"])
        if not complete:
            what = "ends at t=%s, before its stop %ds" % (last, stop)
            if c["role"] == "F":
                sig = ("R-C0-EL3FP trap 1 (empty capture)" if not c["banners"] else
                       "R-C0-EL3FP trap 2 (the capture ends at marker 3: no marker 4)" if (c["m3"] and not c["m4"]) else
                       "a hang or an interrupted capture after marker %s" % ("5" if c["m5"] else "4" if c["m4"] else "3" if c["m3"] else "-"))
                stop_f.append("V1 %s: an F capture %s: %s" % (c["path"], what, sig))
            else:
                invalid.append("V1 %s: an S capture %s (capture damage or an interrupted run)" % (c["path"], what))
            v1.append(c["path"])
    V["V1"] = not v1
    # V2
    v2 = []
    for c in caps:
        if c.get("role") != "F":
            continue
        bad = []
        if "smp=on" not in c["toks"]:
            bad.append("banner has no smp=on")
        extra = [t for t in c["toks"] if t in RESEARCH]
        if extra:
            bad.append("banner has a research token %s" % extra)
        if c["g6"] != 1:
            bad.append("%d G6 line(s), want exactly 1" % c["g6"])
        if c["smp_lines"] != c["g6"]:
            bad.append("%d [SMP] line(s) that are not the one G6" % (c["smp_lines"] - c["g6"]))
        if c["warn"] or c["fatal"]:
            bad.append("WARNING x%d / FATAL x%d" % (c["warn"], c["fatal"]))
        nos = [t for t, l in c["status"] if not window_of(l)["smp33"]]
        if nos:
            bad.append("status line(s) without ' smp=3/3' (first t=%d)" % nos[0])
        if bad:
            v2.append(c["path"])
            stop_f.append("V2 %s: %s - a STOP with a finding (never repeated)" % (c["path"], "; ".join(bad)))
    V["V2"] = not v2
    # V3
    v3 = []
    for c in caps:
        if c.get("role") != "S":
            continue
        bad = []
        if any(t.startswith("smp") for t in c["toks"]):
            bad.append("banner has an smp token")
        if c["smp_lines"]:
            bad.append("%d [SMP] line(s)" % c["smp_lines"])
        if any(" smp=" in l for _, l in c["status"]):
            bad.append("an ' smp=' field in a status line")
        if bad:
            v3.append(c["path"])
            invalid.append("V3 %s: an S capture with %s" % (c["path"], "; ".join(bad)))
    V["V3"] = not v3
    # V4
    v4 = []
    for c in caps:
        nz = []
        for t, l in c["status"]:
            th = re.search(r"throttled=0x([0-9a-fA-F]+)", l)
            if th and int(th.group(1), 16) != 0:
                nz.append(t)
        if nz:
            v4.append(c["path"])
            invalid.append("V4 %s: throttled non-zero at t=%s (a non-deterministic cause: the boot is repeated)" % (c["path"], ",".join(map(str, nz[:6]))))
    V["V4"] = not v4
    # V6
    v6 = []
    for t, d in byt.items():
        if len(d.get("S", [])) == 1 and len(d.get("F", [])) == 1 and d["S"][0]["disk"] != d["F"][0]["disk"]:
            v6.append(t)
            invalid.append("V6 %s: the two images carry different disk= names (%r, %r)" % (t, d["S"][0]["disk"], d["F"][0]["disk"]))
    V["V6"] = not v6
    for k in ("V1", "V2", "V3", "V4", "V6"):
        out("  %s %s" % (k, "holds" if V[k] else "FAILS"))
    out("  V5 (start4.elf of 2026-06-18, no armstub*.bin: Francesco states it before the sitting; not checkable here, not judged)")
    for m in stop_f:
        out("  [STOP] " + m)
    for m in invalid:
        out("  [INVALID] " + m)
    if stop_f:
        out("VERDICT: STOP WITH A FINDING (D6.6 (a), C2). Never repeated: the machine is deterministic and a repeat would hide the evidence. "
            "-DAMINDS_SMP=OFF is the fallback; gate-deep-investigation (Fable) for the finding only. Nothing below is read as a result.")
        return 20
    if invalid:
        out("VERDICT: INVALID BOOT (D6.6 (b)): repeat the boot(s) concerned; nothing is read as a result.")
        return 21
    # --- the tiers
    titles = {}
    for t in STOPS:
        S = windows_of(byt[t]["S"][0], STOPS[t])
        F = windows_of(byt[t]["F"][0], STOPS[t])
        titles[t] = (S, F, judge_title(S, F))
    worst = 0
    und = []
    for t, (S, F, j) in titles.items():
        out("")
        out("--- %s (stop t=%ds): valid windows S=%d F=%d, common %d, n(H)=%d, runs %s" % (
            t, STOPS[t], len(S), len(F), len(j["common"]), j["n"], [(r[0], r[-1], len(r)) for r in runs_of(j["H"])]))
        if j["undetermined"]:
            und.append(t)
            out("    n(H) = %d < 5: UNDETERMINED - not repeated (H is fixed by S alone and the machine is deterministic); the numbers go to Francesco" % j["n"])
        if not j["units"]:
            continue
        for label, ts, s, tier, adv, cov in j["units"]:
            out("    %-18s n=%-3d dR=%s dC=%s%% dI=%s%% dL=%s%% dcyc=%s dm=%s tau=%s -> tier %d%s" % (
                label, s["n"], fl(s["dR"], 2), fl(s["dC"]), fl(s["dI"]), fl(s["dL"]), fl(s["dcyc"], 2), fl(s["dm"], 4), fl(s["tau"], 2), tier,
                ("" if tier == 1 else " (adverse %s, covered %s)" % ("yes" if adv else "no", "yes" if cov else "no"))))
        wu = max(j["units"], key=lambda u: u[3])
        out("    title tier %d; the worst unit: %s, windows t=%s" % (j["tier"], wu[0], ",".join(map(str, wu[1]))))
        out("    window table (t: ratio S/F, cpf S/F, bpf S/F, ipf S/F, lpf S/F, temp_mC S/F; * = in H):")
        for t_ in j["common"]:
            a, b = S[t_], F[t_]
            out("      t=%-4d %s ratio %3d/%3d cpf %s/%s bpf %s/%s ipf %s/%s lpf %s/%s temp %s/%s" % (
                t_, "*" if t_ in j["H"] else " ", a["ratio"], b["ratio"], fl(cpf(a, "cyc"), 1), fl(cpf(b, "cyc"), 1), fl(cpf(a, "brmis"), 3), fl(cpf(b, "brmis"), 3),
                fl(cpf(a, "inst"), 1), fl(cpf(b, "inst"), 1), fl(cpf(a, "l1d"), 2), fl(cpf(b, "l1d"), 2), a["temp"], b["temp"]))
        if j["common"]:
            allw = stats(S, F, j["common"])
            out("    F minus S over ALL common windows (recorded, not judged): n=%d dR=%s dC=%s%% dI=%s%% dL=%s%%" % (
                allw["n"], fl(allw["dR"], 2), fl(allw["dC"]), fl(allw["dI"]), fl(allw["dL"])))
        worst = max(worst, j["tier"])
    out("")
    if und:
        out("VERDICT: UNDETERMINED (n(H) < 5 for %s). Not repeated; the numbers go to Francesco (ADR-0078 D6.3)." % ", ".join(und))
        return 12
    out("OUTCOME = the worst tier of the two titles = tier %d" % worst)
    if worst == 1:
        out("VERDICT: TIER 1 - no candidate effect on the two slowest phases to within the stated thresholds, for H and for every block. R-SMP-FLIP closes at the freeze; the flip ships.")
        return 0
    if worst == 2:
        out("VERDICT: TIER 2 - R0539's reading, not the decision: the numbers, the attribution (brmis coverage; the layout-lottery reading) go to Francesco; "
            "the session never accepts it. If he accepts, R0539 freezes with his words recorded; if he refuses, AMINDS_SMP returns to OFF by a follow-up release.")
        return 10
    out("VERDICT: TIER 3 - STOP. Build F' (the F image with a build-time hold that returns before releasing); sit it if Francesco wishes; "
        "gate-deep-investigation (Fable) for the finding only; R0539 does not freeze.")
    return 11


# ---------------------------------------------------------------------------------------------------------------- the selftest
def W(ratio=95, cyc=1000000, inst=1500000, brmis=10000, l1d=20000, fields=250, thr=0, temp=40000):
    return {"ratio": ratio, "cyc": cyc, "inst": inst, "brmis": brmis, "brpred": 100, "l1d": l1d, "fields": fields, "throttled": thr, "pmu": True,
            "temp": temp, "smp33": True}


def series(ts, **kw):
    return {t: W(**kw) for t in ts}


def scaled(S, ts, p, brmis_add=0, inst_scale=Fraction(1), l1d_scale=Fraction(1), scale_ratio=True):
    """F = S with cycles x (1 + p) in windows ts, ratio_F = ratio_S / (1 + p) when scale_ratio (SPEC 6.5: "ratio scaled"), brmis raised by brmis_add per window"""
    F = {t: dict(w) for t, w in S.items()}
    for t in ts:
        w = F[t]
        w["cyc"] = Fraction(w["cyc"]) * (1 + p)
        w["ratio"] = Fraction(w["ratio"]) / (1 + p) if scale_ratio else Fraction(w["ratio"])
        w["brmis"] = w["brmis"] + brmis_add
        w["inst"] = Fraction(w["inst"]) * inst_scale
        w["l1d"] = Fraction(w["l1d"]) * l1d_scale
    return F


def tier_of(S, F, **kw):
    return judge_title(S, F, **kw)


def capture_text(role, title, windows, stop, g6=1, extra_smp=0, smp33=True, thr=0, research=False, smp_tok=None, name=None, damage=False, truncate_at=None):
    """a synthetic capture in the real format that passes check_flip_grammar.sh (banner, markers 3-5, the G6 line, status lines)"""
    nm = name or ("r0539-bench-f" if role == "F" else "r0539-bench-s")
    cfg = "layout=default kickstart=yes music=on stages=off"
    if role == "F" or smp_tok:
        cfg += " " + (smp_tok or "smp=on")
    if research:
        cfg += " smp-bar=on"
    cfg += " disk=" + title
    L = ["picocom v3.1", "", "=== Aminds IMAGE: %s [%s] ===" % (nm, cfg), "=== Aminds R0374 - Target Configuration ===",
         "[BOOT] 1-2 entry reached, .bss cleared; firmware entry EL=2, running at EL1", "[BOOT] 3 building translation tables, enabling MMU + D-cache + I-cache"]
    if truncate_at == 3:
        return "\n".join(L) + "\n"
    L.append("[BOOT] 4 MMU and caches ENABLED - this line came through the new mapping")
    if role == "F":
        for _ in range(g6):
            L.append("[SMP] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=5/6/6")
        for _ in range(extra_smp):
            L.append("[SMP] refused: already-released")
    L += ["[BOOT] 5 C environment live, machine model linked", "[BOOT] 6 am_machine_init -> AM_OK"]
    for t in range(5, stop + 1, 5):
        w = windows.get(t)
        smp = (" smp=3/3 wk=3/2/1" if smp33 else " smp=2/3 wk=3/2/1") if role == "F" else (" smp=3/3 wk=3/2/1" if smp_tok else "")
        if w is None:
            L.append("[R0449 KS] t=%ds frame=%d ratio=100 pmu=void w=1/0/1/0/1/0%s fifo_empty_drains=0 aw: fields=250 throttled=0x00000000 temp_mC=40000" % (t, t * 50, smp))
            continue
        L.append("[R0449 KS] t=%ds frame=%d pc=$00FC0726 ratio=%d max_step_cck=74 pmu: inst=%d cyc=%d brmis=%d brpred=%d l1d=%d ipc_x100=159 w=16/0/6/0/3/0%s "
                 "fifo_empty_drains=0 max_drain_gap_us=134 vs: off aw: fields=%d fill_min=2168 throttled=0x%08x temp_mC=%d" % (
                     t, t * 50, round(w["ratio"]), round(w["inst"]), round(w["cyc"]), w["brmis"], w["brpred"], round(w["l1d"]), smp, w["fields"],
                     thr if t == 60 else w["throttled"], w["temp"]))
    txt = "\n".join(L) + "\n"
    if damage:
        if role == "F":
            txt = txt.replace("core0-fp=ok", "core0-fp=0k", 1)       # one garbled byte in the G6 line: the grammar rejects it (V1)
        else:
            txt = txt.replace("throttled=", "thr0ttled=", 1)         # one garbled byte in a status line of an S capture: a mandatory field is lost (V1)
    return txt


def selftest():
    fails, n = [], [0]

    def case(name, cond, detail=""):
        n[0] += 1
        if not cond:
            fails.append(name + (": " + detail if detail else ""))
            print("  [FAIL] " + name + (": " + detail if detail else ""))
        else:
            print("  [PASS] " + name)

    ts31 = list(range(30, 185, 5))                       # State of the Art shaped: one run of 31 windows
    caprH = [30, 35, 40, 105, 110, 115, 120] + list(range(180, 210, 5))     # Capricorn One shaped: 3 + 4 + 6
    S31 = series(ts31)
    # identical arms
    case("identical arms: tier 1", tier_of(S31, dict(S31))["tier"] == 1)
    # dR boundary: the ratio difference exactly -1.0 / -1.01 (cycles equal, so dC = 0)
    def dr(diff):
        # cycles +1 % (dC = 1 %, inside tier 1) so that an adverse dR is NOT covered: dcyc = 40 against a band of +-tau = +-20 at dm = 0
        F = _cyc_only(S31, ts31, Fraction("0.01"), scale_ratio=False)
        for w in F.values():
            w["ratio"] = Fraction(w["ratio"]) + Fraction(diff)
        return tier_of(S31, F)["tier"]
    case("dR exactly -1.0 is tier 1", dr("-1") == 1)
    case("dR -1.01 is tier 3", dr("-1.01") == 3, str(dr("-1.01")))
    case("dR exactly +1.0 is tier 1 (non-strict), +1.01 is not", dr("1") == 1 and dr("1.01") != 1)
    case("an adverse dR with no cycle difference is covered (dcyc = 0 in the band): tier 2, not 3", _dr_flat() == 2)
    # dC boundary (exact arithmetic: 4080/4000)
    def dc(p):
        return tier_of(S31, _cyc_only(S31, ts31, Fraction(p), scale_ratio=False))["tier"]
    case("dC exactly +2.0 % is tier 1", dc("0.02") == 1)
    case("dC +2.01 % is tier 3", dc("0.0201") == 3, str(dc("0.0201")))
    case("dC exactly -2.0 % is tier 1, -2.01 % is tier 2 (favourable)", dc("-0.02") == 1 and dc("-0.0201") == 2)
    # a +3 % cycle difference covered by brmis: tier 2; with ipf +1 %: tier 3
    # bpf difference dm = 0.25 per field: 10*dm = 2.5, 20*dm = 5; a +3 % cycle rise on 4000 cyc/field = 120 cyc/field is outside [2.5, 5] ...
    # so brmis is chosen to put dcyc inside [10 dm - tau, 20 dm + tau]: dcyc = 120 -> dm in [120/20, 120/10] = [6, 12] per field -> 8 per field = 2000 per window
    Fc = _cyc_only(S31, ts31, Fraction("0.03"), scale_ratio=False)
    for w in Fc.values():
        w["brmis"] = w["brmis"] + 8 * 250
    j = tier_of(S31, Fc)
    case("+3 % cycles with bpf raised so dcyc is in the band, ipf and lpf unmoved: tier 2", j["tier"] == 2, str(j["tier"]))
    Fi = {t: dict(w) for t, w in Fc.items()}
    for w in Fi.values():
        w["inst"] = Fraction(w["inst"]) * Fraction("1.01")
    case("the same with ipf +1 %: tier 3", tier_of(S31, Fi)["tier"] == 3)
    Ff = _cyc_only(S31, ts31, Fraction("-0.03"), scale_ratio=False)
    case("-3 % favourable: tier 2 whatever dm is", tier_of(S31, Ff)["tier"] == 2)
    for dm_ in (0, 5000, -5000):
        Ffm = {t: dict(w) for t, w in Ff.items()}
        for w in Ffm.values():
            w["brmis"] = max(0, w["brmis"] + dm_)
        if tier_of(S31, Ffm)["tier"] != 2:
            case("-3 % favourable with brmis shifted %d: tier 2" % dm_, False)
            break
    else:
        case("-3 % favourable stays tier 2 with brmis shifted by -5000, 0, +5000 per window", True)
    # the boundaries that matter only when tier 1 is already lost: favourable and adverse sides of exactly +-2.0 % / -1.0 point
    Fb = _cyc_only(S31, ts31, Fraction("0.02"), scale_ratio=False)
    for w in Fb.values():
        w["ratio"] = Fraction(w["ratio"]) + Fraction("1.5")
    case("dC exactly +2.0 % with dR +1.5 (tier 1 lost on dR) is NOT adverse: tier 2", tier_of(S31, Fb)["tier"] == 2, str(tier_of(S31, Fb)["tier"]))
    Fb2 = _cyc_only(S31, ts31, Fraction("-0.025"), scale_ratio=False)
    for w in Fb2.values():
        w["ratio"] = Fraction(w["ratio"]) - 1
    case("dR exactly -1.0 with dC -2.5 % (tier 1 lost on dC) is NOT adverse: tier 2", tier_of(S31, Fb2)["tier"] == 2, str(tier_of(S31, Fb2)["tier"]))
    # tau: a -1.5 point dR with +0.4 % cycles at dm = 0 is covered only through the tau term (dcyc = 16 against tau = 20)
    Ft = _cyc_only(S31, ts31, Fraction("0.004"), scale_ratio=False)
    for w in Ft.values():
        w["ratio"] = Fraction(w["ratio"]) - Fraction("1.5")
    case("tau: dR -1.5 with +0.4 % cycles at dm = 0 is covered through tau (dcyc 16 <= tau 20): tier 2", tier_of(S31, Ft)["tier"] == 2, str(tier_of(S31, Ft)["tier"]))
    # H is fixed by S alone and holds only ratio_S < 100: a cost in windows where S runs at 100 is not judged
    S100 = {t: W(ratio=100 if 100 <= t <= 130 else 95) for t in ts31}
    F100 = _cyc_only(S100, [t for t in ts31 if 100 <= t <= 130], Fraction("0.5"))
    case("windows with ratio_S = 100 are outside H: a +50 % cost there is tier 1", tier_of(S100, F100)["tier"] == 1, str(tier_of(S100, F100)["tier"]))
    case("... and they are not in H", all(S100[t]["ratio"] == 95 for t in tier_of(S100, F100)["H"]))
    # alignment by t: a window missing from F (excluded as throttled) leaves the others aligned; S has a ramp so a shift by one would show
    Sr = {t: W(cyc=1000000 + 50000 * ((t - 30) // 5)) for t in ts31}
    Fr_ = {t: dict(w) for t, w in Sr.items() if t != 100}
    case("alignment is by t: identical arms with one window missing from F stay tier 1", tier_of(Sr, Fr_)["tier"] == 1, str(tier_of(Sr, Fr_)["tier"]))
    case("... n(H) is then 30 (the missing window is in neither arm's H)", tier_of(Sr, Fr_)["n"] == 30)
    case("median is the middle value, not the mean (1, 2, 10)", median([Fraction(1), Fraction(2), Fraction(10)]) == 2)
    # n(H)
    S4 = series([30, 35, 40, 45])
    case("n(H) = 4 is undetermined", tier_of(S4, dict(S4))["undetermined"])
    S5 = series([30, 35, 40, 45, 50])
    case("n(H) = 5 is determined", not tier_of(S5, dict(S5))["undetermined"])
    # medians
    case("median of an odd count", median([Fraction(3), Fraction(1), Fraction(2)]) == 2)
    case("median of an even count is the mean of the middle two", median([Fraction(4), Fraction(1), Fraction(3), Fraction(2)]) == Fraction(5, 2))
    # a window with throttled non-zero is excluded
    cs = parse_capture_text(capture_text("S", "State of the Art (Spaceballs).adf", series(range(5, 185, 5)), 180, thr=1))
    wn = windows_of(cs, 180)
    case("a window with throttled non-zero is excluded from the windows", 60 not in wn and 55 in wn)
    # --- V checks on four synthetic captures, via the full evaluate()
    SOTA, CAP = "State of the Art (Spaceballs).adf", "Capricorn One (Cydonia).adf"
    sota = series(range(5, 185, 5))
    capr = series(range(5, 210, 5))

    def sitting(**over):
        """-> exit code, output lines. over: per-capture kwargs {key: dict}"""
        tmp = tempfile.mkdtemp(prefix="r0539_st.")
        paths = {}
        spec = [("1", "S", SOTA, sota, 180), ("2", "F", SOTA, sota, 180), ("3", "F", CAP, capr, 205), ("4", "S", CAP, capr, 205)]
        for k, role, title, wins, stop in spec:
            kw = over.get(k, {})
            wins2 = kw.pop("windows", wins) if "windows" in kw else wins
            p = os.path.join(tmp, "c%s.log" % k)
            open(p, "w").write(capture_text(role, title, wins2, stop, **kw))
            paths[k] = p
        out = []
        rc = evaluate([paths[k] for k in ("1", "2", "3", "4")], out=out.append)
        for p in paths.values():
            os.remove(p)
        os.rmdir(tmp)
        return rc, out

    rc, out = sitting()
    case("four identical valid captures: tier 1, exit 0", rc == 0, "rc %d" % rc)
    # the warm-up: windows t < 30 never count, even when the arms differ there
    wins_f = {t: (dict(W(ratio=60, cyc=1500000)) if t < 30 else W()) for t in range(5, 185, 5)}
    rc, out = sitting(**{"2": {"windows": wins_f}})
    case("the 30 s warm-up is skipped: a heavy F in t = 5..25 only is tier 1 (exit 0)", rc == 0, "rc %d" % rc)
    rc, out = sitting(**{"2": {"g6": 2}})
    case("an F capture with two G6 lines fails V2 (STOP, exit 20)", rc == 20 and any("V2" in l and "2 G6" in l for l in out), "rc %d" % rc)
    rc, out = sitting(**{"2": {"g6": 0}})
    case("an F capture without a G6 line fails V2 (STOP)", rc == 20)
    rc, out = sitting(**{"4": {"smp_tok": "smp=on"}})
    case("an S capture with smp= fails V3 (invalid, exit 21)", rc == 21 and any("V3" in l for l in out), "rc %d" % rc)
    rc, out = sitting(**{"2": {"smp33": False}})
    case("an F capture with ' smp=2/3' on its status lines fails V2 (STOP)", rc == 20)
    rc, out = sitting(**{"3": {"research": True}})
    case("an F capture whose banner holds a research token fails V2 (STOP)", rc == 20)
    rc, out = sitting(**{"2": {"damage": True}})
    case("a capture with a lost byte (grammar failure) fails V1", rc in (20, 21) and any("V1" in l for l in out), "rc %d" % rc)
    rc, out = sitting(**{"1": {"damage": True}})
    case("an S capture with a lost byte is an invalid boot (exit 21), repeated", rc == 21 and any("V1" in l for l in out), "rc %d" % rc)
    rc, out = sitting(**{"2": {"truncate_at": 3}})
    case("an F capture that ends at marker 3 is R-C0-EL3FP trap 2: STOP (exit 20)", rc == 20 and any("trap 2" in l for l in out), "rc %d" % rc)
    tmpe = tempfile.mkdtemp(prefix="r0539_st.")
    ep = os.path.join(tmpe, "empty.log")
    open(ep, "w").write("")
    rc_e = evaluate([ep, ep, ep, ep], out=lambda s: None)
    case("an empty F capture is R-C0-EL3FP trap 1: STOP (exit 20)", rc_e == 20)
    os.remove(ep); os.rmdir(tmpe)
    rc, out = sitting(**{"1": {"thr": 1}})
    case("throttled non-zero fails V4 (invalid boot, exit 21)", rc == 21 and any("V4" in l for l in out), "rc %d" % rc)
    rc, out = sitting(**{"4": {"name": "r0539-bench-x"}})
    case("a wrong image name is an invalid boot", rc == 21)
    # the roles come from the banners, not from the order or the file names
    tmp = tempfile.mkdtemp(prefix="r0539_st.")
    ps = []
    for i, (role, title, wins, stop) in enumerate([("F", CAP, capr, 205), ("S", SOTA, sota, 180), ("S", CAP, capr, 205), ("F", SOTA, sota, 180)]):
        p = os.path.join(tmp, "zz%d.log" % i)
        open(p, "w").write(capture_text(role, title, wins, stop))
        ps.append(p)
    rc = evaluate(ps, out=lambda s: None)
    case("roles and titles are read from the banners (any order of files): tier 1", rc == 0, "rc %d" % rc)
    for p in ps:
        os.remove(p)
    os.rmdir(tmp)
    # the real rule, end to end, on a confined cost
    S_c = series(caprH)                                  # not contiguous in t: Capricorn-shaped H
    heavy = [t for t in caprH if t >= 180]
    F_c = _cyc_only(S_c, heavy, Fraction("0.08"))
    case("C1 Capricorn-shaped H (3 + 4 + 6 windows), +8 % cycles confined to the 6: NOT tier 1 (tier 3)", tier_of(S_c, F_c)["tier"] == 3,
         str(tier_of(S_c, F_c)["tier"]))
    case("... and the median over H alone (blocks off) would say tier 1 (the revision 1 defect)", tier_of(S_c, F_c, blocks_on=False)["tier"] == 1)
    ten = list(range(100, 150, 5))
    F_s = _cyc_only(S31, ten, Fraction("0.08"))
    case("C1 State-of-the-Art-shaped H (one run of 31), +8 % in 10 consecutive windows: tier 3", tier_of(S31, F_s)["tier"] == 3)
    case("... and the median alone would say tier 1", tier_of(S31, F_s, blocks_on=False)["tier"] == 1)
    three = [70, 75, 80]
    case("+8 % in 3 consecutive windows of the long run is not tier 1", tier_of(S31, _cyc_only(S31, three, Fraction("0.08")))["tier"] == 3)
    two = [70, 75]
    case("+8 % in 2 windows is tier 1 (the stated limit)", tier_of(S31, _cyc_only(S31, two, Fraction("0.08")))["tier"] == 1)
    case("identical arms stay tier 1 with the blocks on", tier_of(S31, dict(S31))["tier"] == 1 and tier_of(S_c, dict(S_c))["tier"] == 1)
    case("a run of 2 windows is not a block", blocks_of([30, 35]) == [])
    case("a run of 3 and a run of 4 are one block each", blocks_of([30, 35, 40]) == [[30, 35, 40]] and blocks_of([30, 35, 40, 45]) == [[30, 35, 40, 45]])
    case("a run of 5 is one block", blocks_of([30, 35, 40, 45, 50]) == [[30, 35, 40, 45, 50]])
    r8 = list(range(30, 70, 5))
    case("a run of 8 windows gives 4 sliding blocks of 5", blocks_of(r8) == [r8[i:i + 5] for i in range(4)])
    case("a gap of more than 5 s splits a run", [len(r) for r in runs_of([30, 35, 40, 50, 55, 60])] == [3, 3])
    # the rule against a malformed capture: the script itself
    tmpm = tempfile.mkdtemp(prefix="r0539_st.")
    gp = os.path.join(tmpm, "garbage.log")
    open(gp, "wb").write(b"\x00\xff garbage, no banner\n[R0449 KS] t=5s ratio=x\n")
    r = subprocess.run([sys.executable, "-I", "-B", os.path.abspath(__file__), gp, gp, gp, gp], capture_output=True, text=True)
    case("the script rejects a malformed capture (exit != 0, no tier printed)", r.returncode not in (0, 10, 11) and "TIER" not in r.stdout, "rc %d" % r.returncode)
    r = subprocess.run([sys.executable, "-I", "-B", os.path.abspath(__file__), gp], capture_output=True, text=True)
    case("the script rejects a call with fewer than four captures (exit 2)", r.returncode == 2)
    os.remove(gp); os.rmdir(tmpm)
    print("%d case(s), %d failed" % (n[0], len(fails)))
    return 1 if fails else 0


def _dr_flat():
    ts = list(range(30, 185, 5))
    S = series(ts)
    F = {t: dict(w) for t, w in S.items()}
    for w in F.values():
        w["ratio"] = Fraction(w["ratio"]) - Fraction("1.01")
    return tier_of(S, F)["tier"]


def _cyc_only(S, ts, p, scale_ratio=True):
    """F = S with cycles x (1 + p) in windows ts; the ratio scaled by 1/(1 + p) (SPEC 6.5) unless scale_ratio is False; inst/brmis/l1d unchanged"""
    return scaled(S, ts, p, scale_ratio=scale_ratio)


def parse_capture_text(txt):
    fd, p = tempfile.mkstemp(prefix="r0539_pc.")
    os.close(fd)
    open(p, "w").write(txt)
    try:
        return parse_capture(p)
    finally:
        os.remove(p)


def main(argv):
    if argv and argv[0] == "--selftest":
        return selftest()
    if len(argv) != 4:
        print(__doc__.split("Validity")[0].strip())
        print("usage: flip_sitting_rule.py CAPTURE x4 | --selftest")
        return 2
    for p in argv:
        if not os.path.isfile(p):
            print("no such capture: %s" % p)
            return 2
    return evaluate(argv)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
