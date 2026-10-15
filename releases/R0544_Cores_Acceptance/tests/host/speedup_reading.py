#!/usr/bin/env python3
"""R0544 (ADR-0083 D1, RATIFIED by Francesco 2026-10-15, "R0544 A-Q1: A1 a; A2 a; A3 a; A4 b; A5 sì in blocco."; specs/cores_acceptance.md section 2)
THE SPEEDUP READING of the shipped cores image (C) against the Frozen Reference (R), with the day-to-day control (P = R0540's F arm, S = R0543's S arm).
It computes; it judges nothing (no pass bar: ADR-0079 D7.4, Q6, Q7 (a)).

    python3 -I -B speedup_reading.py [--identity-proof FILE] [--firmware-note "R=<words>" "C=<words>"] [--c-name NAME] [--s-name NAME]
                                     [--shipped-commit COMMIT] [--images FILE] [--label TEXT] [--control-not-rerun] [--out FILE] CAPTURE x12
    python3 -I -B speedup_reading.py --selftest

Twelve captures, any order (six with --control-not-rerun: R and C only); each capture's ROLE is read from ITS BANNER ("=== Aminds IMAGE: <name> [...] ==="), never from the
file name: R = r0540-bench-r, P = r0540-bench-f, S = --s-name (default r0543-bench-s), C = --c-name (default r0543-bench-f); the title from disk=. Exactly one capture per
(title, role). A leading block of '# ' lines (a committed copy's provenance header) is skipped. R and P stay R0540's; --c-name and --s-name are the parameters that let
R0546 reuse the script on its final image (ADR-0083 D1.9). Frozen scripts are IMPORTED by path, never edited: R0540's reference_sitting_rule.py and check_reference_grammar.sh,
R0543's default_flip_rule.py (its picocom strip and its two grammar checkers).

Validity (before any reading). V1 each capture complete to its stop, t in steps of 5, no gap or duplicate; the grammar (R and P: R0540's checker; C and S: R0543's two checkers
on the capture with picocom's text removed): one rejected line is damage (INVALID), every line rejected is a STOP. V2 the banners (image names, disk= equal across the roles of a
title and equal to the recipe's name; R no smp token; P and C ' smp=on', C ' smp-cores=on', P and S without smp-cores; no research token, board-hash=on, cores-k=on, cores-fw=on,
cores-depth=). V3 P, S, C: exactly one G6 line, no other [SMP] line, ' smp=3/3' on every status line, C no cores: block; R no [SMP] line. V4 throttled=0x00000000 on every
status line. V5 the firmware statements, printed, not checkable. V6 the identity of R (--identity-proof), with --shipped-commit that git diff f4a805f8 COMMIT -- src include
tools third_party reference is empty (C is the shipped machine), with --images the C and S rows of the recipe's table quoted. V7 a WARNING, FATAL or [FAIL], an empty capture, a
banner with no status line, a second banner: STOP. The twelve captures are COMMITTED HISTORY: an INVALID or STOP verdict is a "report to Francesco", never a "repeat" (a repeat is
a new sitting, Q3 (b), which the session does not run).

Exit: 0 UNAMBIGUOUS; 4 AMBIGUOUS (valid; goes to Francesco, the session does not run Q3 (b)); 1 INVALID (report to Francesco); 3 STOP (report to Francesco); 2 usage.
"""
import importlib.util
import os
import re
import shutil
import subprocess
import sys
import tempfile
from fractions import Fraction

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.environ.get("R0544_ROOT") or os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
SECOND = os.environ.get("R0544_SECOND") or os.path.join(HERE, "speedup_reading_2.sh")
R40_PATH = os.path.join(ROOT, "releases", "R0540_Cores_Allocation", "tests", "host", "reference_sitting_rule.py")
R43_PATH = os.path.join(ROOT, "releases", "R0543_Cores_Default_Flip", "tests", "host", "default_flip_rule.py")


def _load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


r40 = _load("r0540_rule", R40_PATH)
r43 = _load("r0543_rule", R43_PATH)

TITLES = r40.TITLES                  # (key, name, recipe disk, stop)
STOP = r40.STOP
DISK = r40.DISK
WARM = 30
FLIP_BASE = "f4a805f8"               # the commit whose src/include/tools/third_party/reference the shipped cores image carries (ADR-0083 D1.7)
HEAVY = range(185, 201, 5)           # Capricorn One's heavy phase: t = 185, 190, 195, 200
MIN_CTL = 5                          # ADR-0083 D1.4 (i)-(iii): the smallest sample whose median ignores two outliers
TOL_MED = 1                          # the integer-rounding bound
TOL_MAX = 2                          # half the claim's 4.4-point margin
EXIT_OK, EXIT_INVALID, EXIT_STOP, EXIT_USAGE, EXIT_AMBIG = 0, 1, 3, 2, 4
RESEARCH = ("smp-fault-test=on", "smp-bar=on", "line-profile=on", "board-hash=on", "cores-k=on", "cores-fw=on")
NO_SPEEDUP = "no speedup shown; neither speedup nor slowdown is established (C is paced: ratio_C >= 100 only)"
SCOPE_TAIL = ("does NOT cover R's own repeatability (one R boot per title) or R0460's 6.3 % layout lottery; the headline floor ({FL}) is smaller than that lottery: "
              "C is shown at or above the Reference to within the lottery, not by a measured margin; only Capricorn One's heavy phase bears on a printed figure.")
NOT_JUDGED = ("NOT JUDGED: no pass bar (ADR-0079 D7.4, Q6, Q7 (a)); R and C are two images, one build per arm per title, so each ratio and floor carries the 6.3 % layout lottery "
              "of R0460 and it is not cancelled here (ADR-0079 D7.5); R0460's 6.3 % is not cancelled; one R boot per title.")
REPORT = "report to Francesco; Q3 (b) is not run by the session"


# ---------------------------------------------------------------------------------------------------------------- parsing
def load(path):
    c = r40.parse_capture(path)
    raw = open(path, "rb").read().decode("utf-8", errors="replace")
    c["fail"] = raw.count("[FAIL]")
    c["cores_block"] = " cores: kind=" in raw
    return c


def valid_windows(cap, stop):
    """the VALID windows of one capture, {t: window}: 30 <= t <= stop, every field read, throttled 0, aw: fields > 0"""
    out = {}
    for t, l in cap["status"]:
        if not (WARM <= t <= stop):
            continue
        w = r40.window_of(l)
        if None in (w["ratio"], w["max_step"], w["temp"], w["fields"], w["late"]) or w["throttled"] != 0 or w["fields"] == 0:
            continue
        out[t] = w
    return out


def klass(w):
    return "exact" if w["late"] == w["fields"] else "paced"


def row_of(wR, wC):
    """R against C: -> dict(cR, cC, kind 'q' both exact / 'f' floor / None, value, label)"""
    cR, cC = klass(wR), klass(wC)
    d = {"cR": cR, "cC": cC, "kind": None, "value": None, "label": "-"}
    if cR == "exact" and cC == "exact":
        d["kind"], d["value"] = "q", Fraction(wC["ratio"], wR["ratio"])
        d["label"] = "speedup %s" % r40.dec(d["value"], 3)
    elif cR == "exact" and cC == "paced":
        d["kind"], d["value"] = "f", Fraction(wC["ratio"], wR["ratio"])
        d["label"] = "speedup %s floor (at least)" % r40.dec(d["value"], 3)
        if d["value"] < 1:
            d["label"] += " - " + NO_SPEEDUP
    elif cR == "paced" and cC == "exact":
        d["label"] = "R paced: no speedup"
    return d


def control_of(P, S):
    """the day-to-day control on the windows where P and S are BOTH exact: -> (ts, d list, verdict text, holds)"""
    ts = [t for t in sorted(P) if t in S and klass(P[t]) == "exact" and klass(S[t]) == "exact"]
    d = [S[t]["ratio"] - P[t]["ratio"] for t in ts]
    if len(ts) < MIN_CTL:
        return ts, d, "INDETERMINATE (%d < %d windows)" % (len(ts), MIN_CTL), False
    med = r40.median(d)
    holds = abs(med) <= TOL_MED and max(abs(x) for x in d) <= TOL_MAX
    if holds:
        return ts, d, "holds (>= %d windows, |median| <= %d, every |d| <= %d)" % (MIN_CTL, TOL_MED, TOL_MAX), True
    return ts, d, "FAILS (median %s, max |d| %d)" % (r40.num(med), max(abs(x) for x in d)), False


def heavy_of(ts, rows, P):
    """Capricorn One's heavy-phase floor: only if every window t=185,190,195,200 is R exact and C paced"""
    tw = [t for t in ts if t in HEAVY]
    if len(tw) != len(HEAVY) or not all(rows[t]["cR"] == "exact" and rows[t]["cC"] == "paced" for t in tw):
        return None
    mR = Fraction(sum(P[t][0]["ratio"] for t in tw), len(tw))
    mC = Fraction(sum(P[t][1]["ratio"] for t in tw), len(tw))
    per = [rows[t]["value"] for t in tw]
    return {"mR": mR, "mC": mC, "floor": mC / mR, "median": r40.median(per), "per": per, "n": len(tw)}


# ---------------------------------------------------------------------------------------------------------------- the canonical lines (compared with the second reader)
def canon(res):
    L = []
    for k, _, _, _ in TITLES:
        t = res["titles"][k]
        L.append("T %s common=%d rexact=%d cexact=%d both=%d floor=%d" % (k, t["common"], t["rexact"], t["cexact"], t["both"], t["floor"]))
        L.append("ROWS %s %s" % (k, " ".join("%d:%s:%s" % (tt, kind, r40.dec(v, 3)) for tt, kind, v in t["rows"]) or "-"))
        h = t["heavy"]
        if k == "capricorn":
            L.append("HEAVY capricorn " + ("none" if h is None else "mR=%s mC=%s floor=%s median=%s" % (r40.dec(h["mR"], 2), r40.dec(h["mC"], 2), r40.dec(h["floor"], 3), r40.dec(h["median"], 3))))
        if res["ctl"] is not None:
            c = res["ctl"][k]
            L.append("CTL %s n=%d med=%s min=%s max=%s holds=%d" % (k, c["n"], c["med"], c["min"], c["max"], 1 if c["holds"] else 0))
    L.append("READING " + ("AMBIGUOUS" if res["amb"] else ("UNAMBIGUOUS" if res["ctl"] is not None else "CONTROL-NOT-RERUN")))
    return L


# ---------------------------------------------------------------------------------------------------------------- validity
def grammar_of(c):
    """-> (checked, rejected, message); R and P by R0540's checker, C and S by R0543's two on the capture with picocom's text removed"""
    if c["role"] in ("R", "P"):
        (n, rej), msg = r40.run_grammar(c["path"])
        return n, rej, msg.split("\n")[0][:160]
    cap = r43.load(c["path"])
    msgs = r43.run_grammar(cap)
    n = len(c["status"])
    bad = [t for t, l in cap["status"] if not r43.status_ok(l)]        # a mandatory field missing: a lost byte
    nrej = len(bad) if bad else (1 if msgs else 0)
    return n, nrej, (msgs[0] if msgs else ("%d status line(s) lack a mandatory field: first t=%d" % (len(bad), bad[0]) if bad else ""))


def git_same_machine(commit):
    r = subprocess.run(["git", "-C", ROOT, "diff", "--quiet", FLIP_BASE, commit, "--", "src", "include", "tools", "third_party", "reference"], capture_output=True, text=True)
    return r.returncode == 0, (r.stderr.strip().split("\n")[0] if r.returncode > 1 else "")


def evaluate(paths, o, out=print):
    """-> (exit code, result dict or None)"""
    names = {"r0540-bench-r": "R", "r0540-bench-f": "P", o["s_name"]: "S", o["c_name"]: "C"}
    roles = "RPSC" if o["control"] else "RC"
    caps = [load(p) for p in paths]
    stop_f, invalid = [], []
    if o.get("label"):
        out("*** %s ***" % o["label"])
    out("=== R0544 speedup reading: %d capture(s); R = the Frozen Reference, C = image %s%s ===" % (len(caps), o["c_name"], "" if o["control"] else " (control not re-run)"))
    for c in caps:
        c["role"], c["title"] = None, None
        if c["name"] is None:
            stop_f.append("V7 %s: no banner - an EMPTY capture or one that printed nothing" % c["path"])
            continue
        if len(c["banners"]) > 1:
            stop_f.append("V7 %s: %d banners - a reboot inside the capture" % (c["path"], len(c["banners"])))
        c["role"] = names.get(c["name"])
        if c["role"] is None or c["role"] not in roles:
            invalid.append("V2 %s: image name %r is not one of %s" % (c["path"], c["name"], "/".join(n for n, r in sorted(names.items()) if r in roles)))
            c["role"] = None
        c["title"] = r40.title_of(c["disk"])
        if c["title"] is None:
            invalid.append("V2 %s: disk=%r is none of the three titles" % (c["path"], c["disk"]))
        elif c["disk"] != DISK[c["title"]]:
            invalid.append("V2 %s: disk=%r is not the recipe's name %r" % (c["path"], c["disk"], DISK[c["title"]]))
        if c["warn"] or c["fatal"] or c["fail"]:
            stop_f.append("V7 %s: WARNING x%d / FATAL x%d / [FAIL] x%d in the capture" % (c["path"], c["warn"], c["fatal"], c["fail"]))
        if not c["status"]:
            stop_f.append("V7 %s: a banner and no status line - a hang before the first status line" % c["path"])
    byt = {}
    for c in caps:
        if c["role"] and c["title"]:
            byt.setdefault(c["title"], {}).setdefault(c["role"], []).append(c)
    for k, _, _, _ in TITLES:
        for r in roles:
            n = len(byt.get(k, {}).get(r, []))
            if n != 1:
                invalid.append("V2 title %s role %s: %d capture(s), want exactly 1" % (k, r, n))
    V = {}
    v1 = []
    for c in caps:
        if not (c["role"] and c["title"] and c["status"]):
            continue
        stop = STOP[c["title"]]
        ts = [t for t, _ in c["status"]]
        if max(ts) < stop:
            invalid.append("V1 %s: the capture ends at t=%ds, before its stop t=%ds" % (c["path"], max(ts), stop))
            v1.append(c["path"])
        gaps = [(a, b) for a, b in zip(ts, ts[1:]) if b - a != 5]
        if gaps or ts[0] % 5:
            invalid.append("V1 %s: the status t values do not run in steps of 5 with no gap (first break %s)" % (c["path"], gaps[0] if gaps else ts[0]))
            v1.append(c["path"])
        if c["t_dups"]:
            invalid.append("V1 %s: %d duplicate status line(s)" % (c["path"], c["t_dups"]))
            v1.append(c["path"])
        if o["grammar"]:
            nchk, nrej, msg = grammar_of(c)
            if nchk and nrej == nchk:
                stop_f.append("V1 %s: the grammar rejects EVERY status line (%d of %d): not damage: %s" % (c["path"], nrej, nchk, msg))
                v1.append(c["path"])
            elif nrej:
                invalid.append("V1 %s: %d of %d status line(s) rejected by the grammar - a lost byte, capture damage: %s" % (c["path"], nrej, nchk, msg))
                v1.append(c["path"])
    V["V1"] = not v1
    v2 = []
    for c in caps:
        tk = c["toks"]
        if c["role"] == "R" and any(t.startswith("smp") for t in tk):
            invalid.append("V2 %s: an R banner with an smp token %s" % (c["path"], tk))
            v2.append(c["path"])
        if c["role"] in ("P", "S", "C") and "smp=on" not in tk:
            invalid.append("V2 %s: a %s banner without smp=on" % (c["path"], c["role"]))
            v2.append(c["path"])
        if c["role"] == "C" and "smp-cores=on" not in tk:
            invalid.append("V2 %s: a C banner without smp-cores=on" % c["path"])
            v2.append(c["path"])
        if c["role"] in ("P", "S") and "smp-cores=on" in tk:
            invalid.append("V2 %s: a %s banner with smp-cores=on" % (c["path"], c["role"]))
            v2.append(c["path"])
        bad = [t for t in tk if t in RESEARCH or t.startswith("cores-depth=")]
        if c["role"] and bad:
            invalid.append("V2 %s: a banner with a research token %s" % (c["path"], bad))
            v2.append(c["path"])
    for k, d in byt.items():
        disks = {x[0]["disk"] for x in d.values() if len(x) == 1}
        if len(disks) > 1:
            invalid.append("V2 %s: the roles of a title carry different disk= %s" % (k, sorted(disks)))
            v2.append(k)
    V["V2"] = not v2 and not [m for m in invalid if m.startswith("V2")]
    v3 = []
    for c in caps:
        if c["role"] in ("P", "S", "C"):
            bad = []
            if c["g6"] != 1:
                bad.append("%d G6 line(s), want exactly 1 (with core0-fp=ok)" % c["g6"])
            if c["smp_lines"] != c["g6"]:
                bad.append("%d [SMP] line(s) that are not a G6 line" % (c["smp_lines"] - c["g6"]))
            nos = [t for t, l in c["status"] if " smp=3/3 " not in l + " "]
            if nos:
                bad.append("status line(s) without ' smp=3/3' (first t=%d)" % nos[0])
            if c["role"] == "C" and c["cores_block"]:
                bad.append("a cores: block (C prints none)")
            if bad:
                stop_f.append("V3 %s: %s" % (c["path"], "; ".join(bad)))
                v3.append(c["path"])
        elif c["role"] == "R" and (c["smp_lines"] or any(" smp=" in l for _, l in c["status"])):
            invalid.append("V3 %s: an R capture with an [SMP] line or an ' smp=' field (the Reference has no SMP code)" % c["path"])
            v3.append(c["path"])
    V["V3"] = not v3
    v4 = []
    for c in caps:
        nz = [t for t, l in c["status"] if " throttled=0x00000000" not in l]
        if nz:
            invalid.append("V4 %s: throttled not 0x00000000 at t=%s" % (c["path"], ",".join(map(str, nz[:6]))))
            v4.append(c["path"])
    V["V4"] = not v4
    idr = r40.check_identity(o["identity"])
    v6 = []
    if idr:
        stop_f.append("V6 %s" % idr)
        v6.append(idr)
    if o["shipped"]:
        same, err = git_same_machine(o["shipped"])
        if not same:
            stop_f.append("V6 git diff %s %s -- src include tools third_party reference is not empty%s: C is not the shipped machine" % (FLIP_BASE, o["shipped"], (" (" + err + ")") if err else ""))
            v6.append("shipped")
    V["V6"] = not v6
    for k in ("V1", "V2", "V3", "V4"):
        out("  %s %s" % (k, "holds" if V[k] else "FAILS"))
    for r, label in (("R", "R and P (the Reference's and R0540's F image)"), ("C", "S and C (R0543's images)")):
        out("  V5 firmware, %s: %s" % (label, ("Francesco's statement: \"%s\" (printed, not checkable here)" % o["firmware"][r]) if o["firmware"].get(r) else "NOT STATED"))
    out("  V6 %s" % ("holds: identity %s%s" % (o["identity"], (", C is the shipped machine (git diff %s %s empty)" % (FLIP_BASE, o["shipped"])) if o["shipped"] else "") if V["V6"] else "FAILS"))
    if o["images"]:
        for l in open(o["images"], encoding="utf-8", errors="replace"):
            if re.match(r"^[SF] ", l):
                out("  V6 recipe row: " + l.strip()[:200])
    for m in stop_f:
        out("  [STOP] " + m)
    for m in invalid:
        out("  [INVALID] " + m)
    nofw = [r for r in "RC" if not o["firmware"].get(r)]
    if stop_f:
        out("VERDICT: STOP WITH A FINDING: committed capture: %s; nothing below is read as a result." % REPORT)
        out(NOT_JUDGED)
        return EXIT_STOP, None
    if invalid:
        out("VERDICT: INVALID: committed capture: %s (a capture of the history cannot be repaired by a repeat except by a new sitting); nothing below is read as a result." % REPORT)
        out(NOT_JUDGED)
        return EXIT_INVALID, None
    W = {}
    res = {"titles": {}, "ctl": {} if o["control"] else None, "amb": []}
    for k, name, _, stop in TITLES:
        for r in roles:
            W[(k, r)] = valid_windows(byt[k][r][0], stop)
    for k, name, _, stop in TITLES:
        R, C = W[(k, "R")], W[(k, "C")]
        P = {t: (R[t], C[t]) for t in sorted(R) if t in C}
        ts = sorted(P)
        rows = {t: row_of(*P[t]) for t in ts}
        exR = [t for t in ts if rows[t]["cR"] == "exact"]
        exC = [t for t in ts if rows[t]["cC"] == "exact"]
        both = [t for t in exR if rows[t]["cC"] == "exact"]
        flo = [t for t in exR if rows[t]["cC"] == "paced"]
        out("")
        out("--- %s (%s, stop t=%ds): common windows %d; R exact %d, C exact %d, both exact %d, floor (R exact, C paced) %d" % (name, k, stop, len(ts), len(exR), len(exC), len(both), len(flo)))
        out("    t     ratio R/C  late/fields R  late/fields C  class R/C     speedup")
        for t in ts:
            a, b = P[t]
            if rows[t]["cR"] == "exact" or rows[t]["cC"] == "exact" or (k == "capricorn" and 185 <= t <= 205):
                out("    t=%-4d %3d/%-3d %6d/%-6d  %6d/%-6d  %s/%s  %s" % (t, a["ratio"], b["ratio"], a["late"], a["fields"], b["late"], b["fields"], rows[t]["cR"], rows[t]["cC"], rows[t]["label"]))
        npaced = sum(1 for t in ts if rows[t]["cR"] == "paced")
        out("    R paced (no speedup printed) in %d of %d common windows; ratio_C median %s min %s max %s; C exact in %d window(s)" % (
            npaced, len(ts), r40.num(r40.median([P[t][1]["ratio"] for t in ts])), min([P[t][1]["ratio"] for t in ts], default="-"), max([P[t][1]["ratio"] for t in ts], default="-"), len(exC)))
        if exC:
            res["amb"].append("A2 %s: C exact in %d window(s) %s" % (k, len(exC), exC[:6]))
        heavy = heavy_of(ts, rows, P) if k == "capricorn" else None
        if k == "sota":
            out("    HEADLINE (floors, at least): " + (", ".join("t=%d %s" % (t, r40.dec(rows[t]["value"], 3)) for t in exR) or "none") + "; no figure in the other %d" % npaced)
        elif k == "capricorn":
            if heavy:
                out("    HEADLINE (heavy phase t=185-200, %d windows, R exact and C paced in each): mean ratio R %s, C %s; FLOOR (at least) = mean_C / mean_R = %s "
                    "(ratio_C is held at its cap by the governor, so this is 100 / mean_R; no measurement of C enters it); per-window floors %s; their median %s" % (
                        heavy["n"], r40.dec(heavy["mR"], 2), r40.dec(heavy["mC"], 2), r40.dec(heavy["floor"], 3), ", ".join(r40.dec(x, 3) for x in heavy["per"]), r40.dec(heavy["median"], 3)))
                if heavy["floor"] < 1:
                    out("    " + NO_SPEEDUP)
            else:
                out("    HEADLINE (heavy phase): not every window t=185-200 is R exact and C paced: no heavy-phase floor")
        else:
            out("    HEADLINE: " + ("no speedup figure: R paced in every common window" if not exR else "floors (at least) in %d window(s): %s" % (len(exR), ", ".join("t=%d %s" % (t, r40.dec(rows[t]["value"], 3)) for t in exR))))
        res["titles"][k] = {"common": len(ts), "rexact": len(exR), "cexact": len(exC), "both": len(both), "floor": len(flo),
                            "rows": [(t, rows[t]["kind"], rows[t]["value"]) for t in exR], "heavy": heavy}
    if o["control"]:
        out("")
        out("--- the day-to-day control (ADR-0083 D1.4): P = R0540's F arm against S = R0543's S arm, windows where BOTH are exact ---")
        out("    title      both-exact windows   median(S-P)   min    max   verdict")
        for k, name, _, stop in TITLES:
            ts, d, v, holds = control_of(W[(k, "P")], W[(k, "S")])
            med = r40.median(d)
            res["ctl"][k] = {"n": len(ts), "med": "-" if med is None else r40.num(med), "min": min(d) if d else "-", "max": max(d) if d else "-", "holds": holds}
            if not holds:
                res["amb"].append("A1 %s: control %s" % (k, v))
            out("    %-10s %5d                %-12s  %4s %4s   %s" % (k, len(ts), res["ctl"][k]["med"], res["ctl"][k]["min"], res["ctl"][k]["max"], v))
            if k == "capricorn":
                out("      heavy phase t=185-200, (t, P, S): %s" % [(t, W[(k, "P")][t]["ratio"], W[(k, "S")][t]["ratio"]) for t in ts if t in HEAVY])
    out("")
    hv = res["titles"]["capricorn"]["heavy"]
    fl = ("%s, %s %%" % (r40.dec(hv["floor"], 3), r40.dec((hv["floor"] - 1) * 100, 1))) if hv and hv["floor"] > 1 else "no heavy-phase floor above 1.000"
    if res["amb"]:
        out("READING: AMBIGUOUS: " + "; ".join(res["amb"]) + " - " + REPORT)
    elif not o["control"]:
        out("READING: control not re-run for this image (ADR-0083 D1.9): A1 is not evaluated and no certificate of \"no day-to-day drift\" is given; A2 does not fire (C is paced in every common window); "
            "the control does not cover the gap between the Reference's sitting and this image's.")
    else:
        pair = "(R0540 F, R0543 S) two days apart" if (o["s_name"], o["c_name"]) == ("r0543-bench-s", "r0543-bench-f") else "(P, S) on different days"
        out('READING: UNAMBIGUOUS - certifies ONLY "no day-to-day drift detected" between two serial images %s; ' % pair + SCOPE_TAIL.replace("{FL}", fl))
    if nofw:
        out("V5 NOT STATED for: %s" % ", ".join(nofw))
    out(NOT_JUDGED)
    return (EXIT_AMBIG if res["amb"] else EXIT_OK), res


# ---------------------------------------------------------------------------------------------------------------- the selftest
def sline_c(ratio, exact=True):
    return {"ratio": ratio, "cyc": 1000000, "inst": 1500000, "brmis": 10000, "brpred": 100, "l1d": 20000, "fields": 250 if exact else 300, "throttled": 0, "temp": 40000}


def selftest():
    tmp = tempfile.mkdtemp(prefix="r0544_st.")
    try:
        return _selftest(tmp)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def _selftest(tmp):
    fails, n = [], [0]

    def case(name, cond, detail=""):
        n[0] += 1
        print("  [%s] %s%s" % ("PASS" if cond else "FAIL", name, (": " + detail) if (detail and not cond) else ""))
        if not cond:
            fails.append(name)

    idgood = os.path.join(tmp, "identity_good.out")
    named, hal, pre, nm_, ni_ = r40.expected_identity()
    open(idgood, "w").write("IDENTITY: PASS named=%s hal=%s patches=%s machine_files=%d include_files=%d manifest=ok\n" % (named, hal, pre, nm_, ni_))
    KEYS = [k for k, _, _, _ in TITLES]
    DISKN = {k: d for k, _, d, _ in TITLES}

    def r40w(ratio, exact=True, **kw):
        d = {"ratio": ratio, "fields": 250, "late": 250 if exact else 240}
        d.update(kw)
        return d

    def default_wins(k, role):
        stop = STOP[k]
        ts = range(5, stop + 6, 5)
        if role == "R":
            if k == "capricorn":
                return {t: r40w({185: 95, 190: 95, 195: 95, 200: 98}.get(t, 100), exact=t in (185, 190, 195, 200)) for t in ts}
            if k == "wb13":
                return {t: r40w(100, exact=False) for t in ts}
            return {t: r40w(95) for t in ts}
        if role == "P":
            return {t: r40w(76) for t in ts}
        if role == "S":
            return {t: sline_c(76) for t in ts}
        return {t: sline_c(100, exact=False) for t in ts}

    def build(over=None, files=None, c_name="r0543-bench-f", s_name="r0543-bench-s", skip=()):
        """-> list of paths. over: {(title, role): dict(wins=..., or text=..., or kwargs of the capture builders, or the post-edits upto/skip_t/header/second_banner)}"""
        over = over or {}
        paths = []
        for k in KEYS:
            for role in "RPSC":
                if (k, role) in skip:
                    continue
                kw = dict(over.get((k, role), {}))
                upto, skip_t, header, second = kw.pop("upto", None), kw.pop("skip_t", ()), kw.pop("header", False), kw.pop("second_banner", False)
                if "text" in kw:
                    txt = kw["text"]
                else:
                    wins = kw.pop("wins", None) or default_wins(k, role)
                    if role in ("R", "P"):
                        nm = kw.pop("name", None)
                        txt = r40.capture_text("R" if role == "R" else "F", k, wins=wins, name=nm, **kw)
                    else:
                        nm = kw.pop("name", None) or (s_name if role == "S" else c_name)
                        txt = r43.capture_text("F" if role == "C" else "S", kw.pop("disk", DISKN[k]), wins, STOP[k], name=nm, **kw)
                L = txt.split("\n")
                if upto is not None:
                    L = [l for l in L if not (l.startswith("[R0449 KS] t=") and int(re.match(r"\[R0449 KS\] t=(\d+)s", l).group(1)) > upto)]
                if skip_t:
                    L = [l for l in L if not any(l.startswith("[R0449 KS] t=%ds " % t) for t in skip_t)]
                if second:
                    L = L + [next(l for l in L if l.startswith("=== Aminds IMAGE"))]
                if header:
                    L = ["# synthetic provenance header (a committed copy's): skipped"] + L
                txt = "\n".join(L)
                fn = (files or {}).get((k, role), "cap_%s_%s.log" % (k, role))
                p = os.path.join(tmp, fn)
                open(p, "w").write(txt)
                paths.append(p)
        return paths

    def opts(**kw):
        d = {"identity": idgood, "firmware": {"R": "start4.elf del 18/06/2026", "C": "il firmware non è cambiato"}, "c_name": "r0543-bench-f", "s_name": "r0543-bench-s",
             "shipped": None, "images": None, "grammar": False, "control": True, "label": None}
        d.update(kw)
        return d

    def run(over=None, files=None, skip=(), second=True, **kw):
        c_name, s_name = kw.get("c_name", "r0543-bench-f"), kw.get("s_name", "r0543-bench-s")
        paths = build(over, files, c_name=c_name, s_name=s_name, skip=skip)
        o = []
        rc, res = evaluate(paths, opts(**kw), out=o.append)
        sec = None
        if second and res is not None:
            extra = ["--c-name", c_name, "--s-name", s_name] + ([] if kw.get("control", True) else ["--control-not-rerun"])
            r = subprocess.run(["bash", SECOND] + extra + paths, capture_output=True, text=True)
            sec = [l for l in r.stdout.splitlines() if l]
        for p in paths:
            os.remove(p)
        return rc, o, res, sec

    def agree(res, sec):
        return res is not None and sec is not None and canon(res) == sec

    def line(o, pat):
        return next((l for l in o if re.search(pat, l)), "")

    # ---- C1: the PROTO figures on a synthetic set: R 95/95/95/98 against C 100 gives 1.044 and the median 1.053
    rc, o, res, sec = run()
    case("C1 a clean set of twelve: exit 0 (UNAMBIGUOUS)", rc == 0, "rc %d: %s" % (rc, [l for l in o if "[" in l][:3]))
    hl = line(o, r"HEADLINE \(heavy phase t=185-200")
    case("C1 the Capricorn One heavy-phase FLOOR (at least) is 1.044 = 100 / 95.75 (mean R 95.75, C 100.00), the median of the four floors 1.053", "mean ratio R 95.75, C 100.00" in hl and "= 1.044" in hl and "their median 1.053" in hl, hl)
    case("C1 the headline is labelled a floor ('FLOOR (at least)') and 'never a slowdown' is not printed", "FLOOR (at least)" in hl and not any("never a slowdown" in l for l in o))
    case("C1 State of the Art: floors 1.053 in every R-exact window, none paced", any("HEADLINE (floors, at least): t=30 1.053" in l for l in o))
    case("C1 Workbench 1.3: 'no speedup figure: R paced in every common window'", any("no speedup figure: R paced in every common window" in l for l in o))
    case("C1 the control holds on the three titles (median 0)", all(res["ctl"][k]["holds"] and res["ctl"][k]["med"] == "0" for k in KEYS) if res else False)
    case("C1 both readers agree on every figure", agree(res, sec), "first %s\nsecond %s" % (canon(res) if res else None, sec))
    rd = line(o, r"^READING")
    # ---- C12: the READING line's scope words
    case("C12 the READING line carries the scope: ONLY 'no day-to-day drift detected', not R's repeatability, not R0460's 6.3 % lottery, the 4.4 % margin smaller than it",
         rd.startswith('READING: UNAMBIGUOUS - certifies ONLY "no day-to-day drift detected"') and "does NOT cover R's own repeatability (one R boot per title)" in rd and "R0460's 6.3 % layout lottery" in rd
         and "(1.044, 4.4 %)" in rd and "smaller than that lottery" in rd and "not by a measured margin" in rd and "only Capricorn One's heavy phase bears on a printed figure" in rd, rd)
    case("C12 the last line is the NOT JUDGED line with the lottery and 'one R boot per title'", o[-1] == NOT_JUDGED and "R0460's 6.3 % is not cancelled; one R boot per title." in o[-1])
    # ---- C2: a floor below 1 prints the 'no speedup shown' words
    w = default_wins("sota", "R")
    w[90] = r40w(101)
    w[100] = r40w(114)
    rc, o, res, sec = run({("sota", "R"): {"wins": w}})
    case("C2 a floor below 1.000 (R 101, C 100) prints 'no speedup shown; neither speedup nor slowdown is established'",
         "speedup 0.990 floor (at least) - no speedup shown; neither speedup nor slowdown is established (C is paced: ratio_C >= 100 only)" in line(o, r"t=90 "), line(o, r"t=90 "))
    case("C2 ... and 0.877 for R 114", "speedup 0.877" in line(o, r"t=100 ") and "no speedup shown" in line(o, r"t=100 "), line(o, r"t=100 "))
    case("C2 both readers agree", agree(res, sec))
    # ---- C3: both exact prints the quotient (class both exact: C exact is A2: AMBIGUOUS, exit 4)
    wc = default_wins("sota", "C")
    wc[60] = sline_c(110)
    rc, o, res, sec = run({("sota", "C"): {"wins": wc}})
    case("C3 both exact (R 95, C 110 at t=60): the quotient 1.158 is printed; and that is A2: AMBIGUOUS, exit 4", rc == 4 and "speedup 1.158" in line(o, r"t=60 ") and "floor" not in line(o, r"t=60 "), "rc %d %s" % (rc, line(o, r"t=60 ")))
    case("C3 ... the READING line names A2 and says 'report to Francesco; Q3 (b) is not run by the session'", "A2 sota" in line(o, r"^READING") and REPORT in line(o, r"^READING"), line(o, r"^READING"))
    case("C3 ... both readers agree (a both-exact row is kind q)", agree(res, sec))
    # ---- C4: R paced prints no speedup
    case("C4 R paced: 'R paced: no speedup' and no value", row_of(r40w(100, exact=False), r40w(100))["label"] == "R paced: no speedup" and row_of(r40w(100, exact=False), r40w(100))["value"] is None)
    case("C4 R exact, C paced is a floor; both paced prints nothing", row_of(r40w(95), r40w(100, exact=False))["kind"] == "f" and row_of(r40w(95, exact=False), r40w(100, exact=False))["label"] == "-")
    case("C4 late == fields is exact; late = fields - 1 is paced", klass(r40w(90)) == "exact" and klass(r40w(90, exact=False)) == "paced" and klass({"late": 249, "fields": 250}) == "paced")
    # ---- C5: alignment by t, a window with fields=0 dropped
    wr = default_wins("sota", "R")
    wr[60] = r40w(95, fields=0)
    rc, o, res, sec = run({("sota", "R"): {"wins": wr}})
    case("C5 alignment by t: a window with fields=0 is dropped, the common windows are 30", any(l.startswith("--- State of the Art") and "common windows 30;" in l for l in o) and not line(o, r"t=60 "), line(o, r"^--- State"))
    case("C5 both readers agree", agree(res, sec))
    one = build(skip=[(k, r) for k in KEYS for r in "RPSC" if (k, r) != ("sota", "R")])[0]
    case("C5 our valid_windows equals R0540's windows_of on a synthetic capture", valid_windows(r40.parse_capture(one), 180) == r40.windows_of(r40.parse_capture(one), 180) and len(valid_windows(r40.parse_capture(one), 180)) == 31)
    os.remove(one)
    # ---- C6: roles from banners, swapped file names
    files = {("sota", "R"): "cap_sota_C.log", ("sota", "C"): "cap_sota_R.log", ("sota", "P"): "cap_sota_S.log", ("sota", "S"): "cap_sota_P.log"}
    rc, o, res, sec = run(files=files)
    case("C6 captures with swapped file names are read by their banners: exit 0, the same 1.044", rc == 0 and "= 1.044" in line(o, r"HEADLINE \(heavy"), "rc %d" % rc)
    rc, o, res, sec = run({("wb13", "R"): {"name": "r0540-bench-x"}}, second=False)
    case("C6 an unknown image name: V2, exit 1 and 'report to Francesco'", rc == 1 and any("V2" in l and "r0540-bench-x" in l for l in o) and any("report to Francesco" in l for l in o), "rc %d" % rc)
    # ---- C7: the control at its edges
    def ctl_case(_unused, dS_fn, label, want_hold, want_n=None):
        wsx = {}
        for t in range(5, 186, 5):
            wsx[t] = sline_c(76 + dS_fn(t))
        rc, o, res, sec = run({("sota", "S"): {"wins": wsx}})
        got = res["ctl"]["sota"] if res else None
        case("C7 " + label, got is not None and got["holds"] == want_hold and (want_n is None or got["n"] == want_n), str(got))
        return rc, res, sec
    ctl_case(0, lambda t: 1 if t % 10 == 0 or t % 15 == 0 else 0, "median +1 holds (|median| <= 1)", True)
    rc, res, sec = ctl_case(0, lambda t: 2, "median 2 fails (A1)", False)
    case("C7 ... and the verdict is AMBIGUOUS (exit 4), both readers agree", rc == 4 and agree(res, sec), "rc %d" % rc)
    ctl_case(0, lambda t: -2 if t == 60 else 0, "one window at -2 holds", True)
    ctl_case(0, lambda t: -3 if t == 60 else 0, "one window at -3 fails", False)
    wsx = {t: sline_c(76) if t <= 50 else sline_c(76, exact=False) for t in range(5, 186, 5)}       # windows 30..50 are exact (5), later paced: 5 windows hold, 4 do not
    rc, o, res, sec = run({("sota", "S"): {"wins": wsx}})
    case("C7 5 both-exact windows is enough (holds); 4 is INDETERMINATE and AMBIGUOUS", res["ctl"]["sota"]["n"] == 5 and res["ctl"]["sota"]["holds"], str(res["ctl"]["sota"]))
    wsx = {t: sline_c(76) if t <= 45 else sline_c(76, exact=False) for t in range(5, 186, 5)}
    rc, o, res, sec = run({("sota", "S"): {"wins": wsx}})
    case("C7 4 windows: INDETERMINATE (exit 4), both readers agree", rc == 4 and res["ctl"]["sota"]["n"] == 4 and not res["ctl"]["sota"]["holds"] and agree(res, sec), "rc %d" % rc)
    # ---- C8: validity V1-V7 (R0540's C5-C9)
    thr = default_wins("capricorn", "R")
    thr[60] = r40w(95, thr=0x50005)
    rc, o, res, sec = run({("capricorn", "R"): {"wins": thr}}, second=False)
    case("C8 V4 throttled non-zero: INVALID, exit 1, 'report to Francesco', never 'repeat'", rc == 1 and any("V4" in l for l in o) and any("report to Francesco" in l for l in o) and not any("repeat the boot" in l.lower() for l in o), "rc %d" % rc)
    rc, o, res, sec = run({("wb13", "C"): {"upto": 195}}, second=False)
    case("C8 V1 a capture that ends before its stop: exit 1", rc == 1 and any("V1" in l and "before its stop" in l for l in o), "rc %d" % rc)
    rc, o, res, sec = run({("sota", "P"): {"skip_t": (100,)}}, second=False)
    case("C8 V1 a gap in t: exit 1", rc == 1 and any("V1" in l and "steps of 5" in l for l in o), "rc %d" % rc)
    rc, o, res, sec = run({("sota", "S"): {"text": ""}}, second=False)
    case("C8 V7 an empty capture: STOP, exit 3", rc == 3 and any("EMPTY capture" in l for l in o), "rc %d" % rc)
    rc, o, res, sec = run({("sota", "C"): {"warn": True}}, second=False)
    case("C8 V7 a WARNING: STOP, exit 3", rc == 3 and any("WARNING x1" in l for l in o), "rc %d" % rc)
    rc, o, res, sec = run({("wb13", "R"): {"second_banner": True}}, second=False)
    case("C8 V7 a second banner: STOP, exit 3", rc == 3 and any("banners" in l and "V7" in l for l in o), "rc %d" % rc)
    rc, o, res, sec = run({("capricorn", "C"): {"g6": 0}}, second=False)
    case("C8 V3 a C capture without a G6 line: STOP, exit 3", rc == 3 and any("V3" in l and "G6" in l for l in o), "rc %d" % rc)
    rc, o, res, sec = run({("capricorn", "C"): {"cores_block": True}}, second=False)
    case("C8 V3 a C capture with a cores: block: STOP, exit 3", rc == 3 and any("V3" in l and "cores: block" in l for l in o), "rc %d" % rc)
    rc, o, res, sec = run({("sota", "R"): {"extra_smp": 1}}, second=False)
    case("C8 V3 an R capture with an [SMP] line: INVALID, exit 1", rc == 1 and any("V3" in l and "R capture" in l for l in o), "rc %d" % rc)
    rc, o, res, sec = run({("sota", "C"): {"cores_tok": False}}, second=False)
    case("C8 V2 a C banner without smp-cores=on: INVALID, exit 1", rc == 1 and any("V2" in l and "smp-cores=on" in l for l in o), "rc %d" % rc)
    rc, o, res, sec = run({("sota", "S"): {"research": "board-hash=on"}}, second=False)
    case("C8 V2 an S banner with board-hash=on: INVALID, exit 1", rc == 1 and any("V2" in l and "research token" in l for l in o), "rc %d" % rc)
    rc, o, res, sec = run({("wb13", "S"): {"disk": "Wb13_1.adf.bak"}}, second=False)
    case("C8 V2 a role with a different disk=: INVALID, exit 1", rc == 1 and any("V2" in l and "disk=" in l for l in o), "rc %d" % rc)
    rc, o, res, sec = run(identity=None, second=False)
    case("C8 V6 no --identity-proof: STOP, exit 3", rc == 3 and any("V6" in l for l in o), "rc %d" % rc)
    idfail = os.path.join(tmp, "identity_fail.out")
    open(idfail, "w").write("[FAIL] stage 4: x\nIDENTITY: FAIL\n")
    rc, o, res, sec = run(identity=idfail, second=False)
    case("C8 V6 an identity proof with a FAIL line: STOP, exit 3", rc == 3 and any("V6" in l and "FAIL" in l for l in o), "rc %d" % rc)
    rc, o, res, sec = run(shipped="0000000000000000000000000000000000000000", second=False)
    case("C8 V6 --shipped-commit that git does not know: STOP, exit 3", rc == 3 and any("V6 git diff" in l for l in o), "rc %d" % rc)
    rc, o, res, sec = run(firmware={}, second=False)
    case("C8 V5 no firmware note: exit 0 and 'V5 NOT STATED' printed", rc == 0 and any("V5 NOT STATED" in l for l in o) and any("V5 firmware, R" in l and "NOT STATED" in l for l in o), "rc %d" % rc)
    # ---- the grammar (the frozen checkers, on two synthetic captures)
    rc, o, res, sec = run(grammar=True, second=False)
    case("C8 V1 the frozen grammar checkers (R0540's on R and P, R0543's two on S and C) accept the synthetic set: exit 0", rc == 0, "rc %d: %s" % (rc, [l for l in o if "[" in l][:4]))
    rc, o, res, sec = run({("capricorn", "C"): {"damage": "field"}}, grammar=True, second=False)
    case("C8 V1 one status line of C with a lost byte: INVALID, exit 1, 'report to Francesco'", rc == 1 and any("V1" in l and "[INVALID]" in l for l in o) and any("report to Francesco" in l for l in o), "rc %d %s" % (rc, [l for l in o if "V1" in l][:2]))
    # ---- C9: a '# ' header is skipped
    rc, o, res, sec = run({("sota", "R"): {"header": True}}, second=False)
    case("C9 a committed copy's '# ' provenance header is skipped: exit 0", rc == 0, "rc %d" % rc)
    # ---- C10: --c-name for another image
    rc, o, res, sec = run(c_name="r0546-bench-f")
    case("C10 --c-name for another image: exit 0, the same 1.044; both readers agree (the second reader takes the name too)", rc == 0 and "= 1.044" in line(o, r"HEADLINE \(heavy") and agree(res, sec), "rc %d" % rc)
    rc, o, res, sec = run()
    rc2, o2, res2, sec2 = run(c_name="r0546-bench-f")
    case("C10 ... and for a changed C name the pair is no longer named 'two days apart'", "two days apart" in line(o, r"^READING") and "two days apart" not in line(o2, r"^READING") and "(P, S) on different days" in line(o2, r"^READING"))
    # the old name as C when --c-name changed: a wrong image
    paths = build()
    o3 = []
    rc3, _ = evaluate(paths, opts(c_name="r0546-bench-f"), out=o3.append)
    case("C10 the old C name when --c-name is r0546-bench-f: V2, exit 1", rc3 == 1 and any("V2" in l for l in o3))
    # ---- control not re-run
    rc, o, res, sec = run(skip=[(k, r) for k in KEYS for r in "PS"], control=False)
    case("C13 --control-not-rerun with six captures: exit 0 and the READING line says 'control not re-run for this image'", rc == 0 and "control not re-run for this image" in line(o, r"^READING") and "UNAMBIGUOUS" not in line(o, r"^READING"), "rc %d %s" % (rc, line(o, r"^READING")))
    case("C13 ... both readers agree", agree(res, sec))
    # ---- C14: an invalid committed capture prints 'report to Francesco', exit 1
    rc, o, res, sec = run({("sota", "S"): {"upto": 120}}, second=False)
    case("C14 an invalid committed capture: 'committed capture: report to Francesco', exit 1, never 'repeat'", rc == 1 and any(l.startswith("VERDICT: INVALID: committed capture: report to Francesco") for l in o) and not any("repeat the boot" in l.lower() for l in o), "rc %d" % rc)
    # ---- the preview label
    rc, o, res, sec = run(label="preview on the pre-R0546 image, not the acceptance reading (A4 b)", second=False)
    case("C15 --label is printed first", o[0] == "*** preview on the pre-R0546 image, not the acceptance reading (A4 b) ***")
    # ---- C16: the twelve COMMITTED captures through both readers (the PROTO figures: 1.044, three floors on State of the Art, none on Workbench 1.3)
    t40, t43 = os.path.join(ROOT, "releases", "R0540_Cores_Allocation", "tests", "target"), os.path.join(ROOT, "releases", "R0543_Cores_Default_Flip", "tests", "target")
    real = [os.path.join(t40, f) for f in ("01-r-sota.log", "02-f-sota.log", "03-f-capricorn.log", "04-r-capricorn.log", "05-r-wb13.log", "06-f-wb13.log")] + \
           [os.path.join(t43, f) for f in ("r0543_1_s_sota.log", "r0543_2_f_sota.log", "r0543_3_f_capricorn.log", "r0543_4_s_capricorn.log", "r0543_5_s_wb13.log", "r0543_6_f_wb13.log")]
    o = []
    rc, res = evaluate(real, opts(identity=os.path.join(t40, "reference_identity.out")), out=o.append)
    r = subprocess.run(["bash", SECOND] + real, capture_output=True, text=True)
    hl = line(o, r"HEADLINE \(heavy phase")
    case("C16 the twelve committed captures: exit 0, UNAMBIGUOUS, the heavy-phase floor 1.044 (mean R 95.75), median 1.053", rc == 0 and "= 1.044" in hl and "mean ratio R 95.75" in hl and "their median 1.053" in hl, "rc %d" % rc)
    case("C16 ... State of the Art floors 0.990, 1.010, 1.000; Workbench 1.3 no figure", any("HEADLINE (floors, at least): t=90 0.990, t=100 1.010, t=105 1.000" in l for l in o) and any("no speedup figure: R paced in every common window" in l for l in o))
    case("C16 ... the control: 31, 14 and 35 windows, median 0, holds", res is not None and [res["ctl"][k]["n"] for k in KEYS] == [31, 14, 35] and all(res["ctl"][k]["holds"] and res["ctl"][k]["med"] == "0" for k in KEYS))
    case("C16 ... the second reader agrees line by line", res is not None and canon(res) == [l for l in r.stdout.splitlines() if l])
    # ---- usage
    r = subprocess.run([sys.executable, "-I", "-B", os.path.abspath(__file__)] + build()[:11], capture_output=True, text=True)
    case("C11 usage: fewer than twelve captures is exit 2", r.returncode == 2, "rc %d" % r.returncode)
    r = subprocess.run([sys.executable, "-I", "-B", os.path.abspath(__file__), "--identity-proof", idgood] + build(), capture_output=True, text=True)
    case("C11 the command line end to end on twelve synthetic captures: exit 0 and the READING line printed", r.returncode == 0 and "READING: UNAMBIGUOUS" in r.stdout, "rc %d" % r.returncode)
    print("%d case(s), %d failed" % (n[0], len(fails)))
    return 1 if fails else 0


# ---------------------------------------------------------------------------------------------------------------- main
def main(argv):
    if argv == ["--selftest"]:
        return selftest()
    o = {"identity": None, "firmware": {}, "c_name": "r0543-bench-f", "s_name": "r0543-bench-s", "shipped": None, "images": None, "grammar": True, "control": True, "label": None}
    outf, paths, i = None, [], 0
    while i < len(argv):
        a = argv[i]
        if a == "--control-not-rerun":
            o["control"] = False
            i += 1
        elif a == "--firmware-note":
            i += 1
            while i < len(argv) and re.match(r"^[RC]=", argv[i]):
                o["firmware"][argv[i][0]] = argv[i][2:]
                i += 1
        elif a in ("--identity-proof", "--c-name", "--s-name", "--shipped-commit", "--images", "--label", "--out") and i + 1 < len(argv):
            key = {"--identity-proof": "identity", "--c-name": "c_name", "--s-name": "s_name", "--shipped-commit": "shipped", "--images": "images", "--label": "label", "--out": None}[a]
            if key:
                o[key] = argv[i + 1]
            else:
                outf = argv[i + 1]
            i += 2
        else:
            paths.append(a)
            i += 1
    want = 12 if o["control"] else 6
    if len(paths) != want or not all(os.path.isfile(p) for p in paths) or (o["images"] and not os.path.isfile(o["images"])):
        print(__doc__.split("Validity (before")[0].strip())
        print("usage: speedup_reading.py [options] CAPTURE x%d | --selftest" % want)
        return EXIT_USAGE
    lines = []

    def out(s):
        print(s)
        lines.append(s)
    rc, _ = evaluate(paths, o, out=out)
    if outf:
        with open(outf, "w", encoding="utf-8") as f:
            f.write("\n".join(lines) + "\n")
    return rc


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
