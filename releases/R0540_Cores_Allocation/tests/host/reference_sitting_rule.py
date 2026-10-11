#!/usr/bin/env python3
"""R0540 (specs/reference_baseline.md section 4; ADR-0079 D7.4-D7.5, RATIFIED by Francesco 2026-10-11, "A-Q2: (i); A-Q3: (a); A-Q1: sì a tutti
i gruppi, 256; Manifest: (a).") - THE RULE SCRIPT OF THE REFERENCE BASELINE SITTING. It computes; it judges nothing (Q6, Q7 (a)).

    python3 -I -B reference_sitting_rule.py [--identity-proof FILE] [--firmware-note "<Francesco's words>"] [--out FILE] CAPTURE x6
    python3 -I -B reference_sitting_rule.py --selftest

The six captures of the sitting R F F R R F, in any order: each capture's role is read from ITS BANNER ("=== Aminds IMAGE: r0540-bench-r|-f
[... disk=<name>] ==="), never from its file name; the title from disk= (State of the Art -> sota, stop 180; Capricorn One -> capricorn, 205;
Wb13_1.adf -> wb13, 200). A leading block of '# ' lines (the provenance header a committed copy carries, as R0539's) is skipped.

Validity first (section 4.3). V1 complete to the stop, t in steps of 5 with no gap, every status line with 30 <= t <= stop in the arm's grammar
(check_reference_grammar.sh): one rejected line is capture damage (INVALID, repeated), every line rejected is a finding (R-REF-LINE: STOP).
V2 exactly one banner, a known image name and diskette, the same disk= on both arms of a title, no smp token on R, ' smp=on' and no research
token on F (INVALID). V2b a second banner (STOP). V3 F: exactly one G6 line, no other [SMP] line, ' smp=3/3' on every status line (STOP);
R: no [SMP] line (INVALID). V4 throttled=0x00000000 on every status line (INVALID). V5 Francesco's firmware statement, printed, not checkable.
V6 the identity proof (STOP). A WARNING or FATAL anywhere, an empty capture, a capture with a banner and no status line: STOP.

What is computed (section 4.4). A valid window: 30 <= t <= stop, aw: fields > 0, throttled = 0. Windows of the two arms of a title are aligned
by t (common windows only). An arm's window is EXACT if late == fields (the late= that follows 'aw: fields=', never the vs: block's), PACED
otherwise. Both exact: T = 100 x 96,450 / ratio per arm and the speedup ratio_F / ratio_R; R exact, F paced: the speedup marked 'F paced: floor';
R paced, F exact: 'R paced: no speedup' and no T_R; both paced: nothing. For F, cpf/ipf/bpf/lpf recorded (l1d is event 0x03, L1D_CACHE_REFILL).

Exit code: 0 valid and printed; 1 an INVALID boot (repeated); 3 a STOP with a finding (never repeated); 2 usage. --selftest: 0 pass, 1 a case fails.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile
from fractions import Fraction

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("R0540_REPO") or os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))
GRAMMAR = os.path.join(HERE, "check_reference_grammar.sh")
HALFILE = os.path.join(HERE, "..", "target", "reference_hal_commit.txt")
TITLES = (("sota", "State of the Art", "State of the Art (Spaceballs).adf", 180),
          ("capricorn", "Capricorn One", "Capricorn One (Cydonia).adf", 205),
          ("wb13", "Wb13_1.adf", "Wb13_1.adf", 200))
STOP = {k: s for k, _, _, s in TITLES}
DISK = {k: d for k, _, d, _ in TITLES}
WARM = 30
T_LINE = 96450                       # the real-time line, in cycles (ADR-0077 D1.1): T = 100 x T_LINE / ratio
EXIT_OK, EXIT_INVALID, EXIT_STOP, EXIT_USAGE = 0, 1, 3, 2
NAMES = {"r0540-bench-r": "R", "r0540-bench-f": "F"}
BANNER = re.compile(r"^=== Aminds IMAGE: (\S+) \[([^\]]*)\]")
G6 = re.compile(r"^\[SMP\] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=[0-9]+/[0-9]+/[0-9]+$")
STATUS = re.compile(r"^\[R0449 KS\] t=(\d+)s ")
AW = re.compile(r" aw: fields=(\d+) fill_min=(?:\d+|none) rs_step=(?:\d+\.\.\d+|none) lead_min_us=(?:-?\d+|none) late=(\d+)")
PMU = re.compile(r" pmu: inst=(\d+) cyc=(\d+) brmis=(\d+) brpred=(\d+) l1d=(\d+)")
RESEARCH = ("smp-fault-test=on", "smp-bar=on", "line-profile=on")
IDLINE = re.compile(r"^IDENTITY: PASS named=(\S+) hal=(\S+) patches=(\S+) machine_files=(\d+) include_files=(\d+) manifest=ok$")
NOT_JUDGED = ("NOT JUDGED: no pass bar (ADR-0079 D7.4, Q6, Q7 (a)); these are the milestone's denominators; R and F are two images, one build per arm per title, so each ratio and speedup carries the 6.3 % layout lottery of R0460 and it is not cancelled here (ADR-0079 D7.5); R0538 R7's context line is replaced, not judged.")


# ---------------------------------------------------------------------------------------------------------------- parsing
def title_of(disk):
    for k, sub, _, _ in TITLES:
        if sub in (disk or ""):
            return k
    return None


def parse_capture(path):
    raw = open(path, "rb").read().decode("utf-8", errors="replace")
    lines = [l.rstrip("\r") for l in raw.split("\n")]
    k = 0
    while k < len(lines) and lines[k].startswith("# "):        # a committed copy's provenance header (R0539's form), not console text
        k += 1
    lines = lines[k:]
    cap = {"path": path, "banners": [], "name": None, "cfg": "", "toks": [], "disk": None, "status": [], "g6": 0, "smp_lines": 0,
           "warn": 0, "fatal": 0, "t_dups": 0, "nonempty": any(l.strip() for l in lines)}
    seen = set()
    for l in lines:
        if "WARNING" in l:
            cap["warn"] += 1
        if "FATAL" in l:
            cap["fatal"] += 1
        m = BANNER.match(l)
        if m:
            cap["banners"].append(m.group(1))
            if cap["name"] is None:
                cap["name"], cap["cfg"] = m.group(1), m.group(2)
                md = re.search(r"(?:^| )disk=(.*)$", cap["cfg"])
                cap["disk"] = md.group(1) if md else None
                cap["toks"] = (cap["cfg"][:md.start()] if md else cap["cfg"]).split()
            continue
        if cap["name"] is None:
            continue
        if l.startswith("[SMP] "):
            cap["smp_lines"] += 1
            if G6.match(l):
                cap["g6"] += 1
        ms = STATUS.match(l)
        if ms:
            t = int(ms.group(1))
            if t in seen:
                cap["t_dups"] += 1
            seen.add(t)
            cap["status"].append((t, l))
    return cap


def window_of(line):
    """the numbers of one status line (None for a field that is absent)"""
    g = lambda rx: re.search(rx, line)
    r, ms, th, tm, aw, pm = g(r" ratio=(\d+)"), g(r" max_step_cck=(\d+)"), g(r" throttled=0x([0-9A-Fa-f]{8})"), g(r" temp_mC=(\d+)"), AW.search(line), PMU.search(line)
    w = {"ratio": int(r.group(1)) if r else None, "max_step": int(ms.group(1)) if ms else None,
         "throttled": int(th.group(1), 16) if th else None, "temp": int(tm.group(1)) if tm else None,
         "fields": int(aw.group(1)) if aw else None, "late": int(aw.group(2)) if aw else None, "pmu": None}
    if pm:
        w["pmu"] = {"inst": int(pm.group(1)), "cyc": int(pm.group(2)), "brmis": int(pm.group(3)), "brpred": int(pm.group(4)), "l1d": int(pm.group(5))}
    return w


def windows_of(cap, stop):
    """the VALID windows of one capture, {t: window}: 30 <= t <= stop, aw: fields > 0, throttled = 0, every field read"""
    out = {}
    for t, l in cap["status"]:
        if not (WARM <= t <= stop):
            continue
        w = window_of(l)
        if None in (w["ratio"], w["max_step"], w["temp"], w["fields"], w["late"]) or w["throttled"] != 0 or w["fields"] == 0:
            continue
        out[t] = w
    return out


# ---------------------------------------------------------------------------------------------------------------- arithmetic
def klass(w):
    return "exact" if w["late"] == w["fields"] else "paced"


def T_of(ratio):
    """cycles a line, nearest integer (half up): 100 x 96,450 / ratio"""
    x = Fraction(100 * T_LINE, ratio)
    return (x + Fraction(1, 2)).numerator // (x + Fraction(1, 2)).denominator


def speedup_of(rR, rF):
    return Fraction(rF, rR)


def dec(x, nd):
    """x (a Fraction) rounded half up to nd decimals, as text"""
    q = Fraction(x) * 10 ** nd + Fraction(1, 2)
    v = q.numerator // q.denominator
    s = str(abs(v)).rjust(nd + 1, "0")
    return ("-" if v < 0 else "") + (s[:-nd] + "." + s[-nd:] if nd else s)


def median(xs):
    xs = sorted(Fraction(x) for x in xs)
    n = len(xs)
    if n == 0:
        return None
    return xs[n // 2] if n % 2 else (xs[n // 2 - 1] + xs[n // 2]) / 2


def aligned(R, F):
    """the windows of the two arms aligned BY t (the same Amiga time is the same machine state), common windows only: {t: (R window, F window)}"""
    return {t: (R[t], F[t]) for t in sorted(R) if t in F}


def row_of(wR, wF):
    """-> dict: the classes, T per exact arm, the speedup (a Fraction or None) and its label"""
    cR, cF = klass(wR), klass(wF)
    d = {"cR": cR, "cF": cF, "T_R": None, "T_F": None, "speedup": None, "label": "-"}
    if cR == "exact":
        d["T_R"] = T_of(wR["ratio"])
    if cF == "exact":
        d["T_F"] = T_of(wF["ratio"])
    if cR == "exact" and cF == "exact":
        d["speedup"] = speedup_of(wR["ratio"], wF["ratio"])
        d["label"] = "speedup %s" % dec(d["speedup"], 3)
    elif cR == "exact" and cF == "paced":
        d["speedup"] = speedup_of(wR["ratio"], wF["ratio"])
        d["label"] = "speedup %s F paced: floor" % dec(d["speedup"], 3)
    elif cR == "paced" and cF == "exact":
        d["label"] = "R paced: no speedup"
    return d


def per_f(w):
    """F's PMU rates per field, recorded and not judged; None for a pmu=void window (absent, not zero)"""
    p = w["pmu"]
    if p is None:
        return None
    f = w["fields"]
    return {"cpf": Fraction(p["cyc"], f), "ipf": Fraction(p["inst"], f), "bpf": Fraction(p["brmis"], f), "lpf": Fraction(p["l1d"], f)}


def summarise(key, R, F):
    """-> dict: the per-title summary of section 4.4"""
    P = aligned(R, F)
    ts = sorted(P)
    rows = {t: row_of(*P[t]) for t in ts}
    exR = [t for t in ts if rows[t]["cR"] == "exact"]
    exF = [t for t in ts if rows[t]["cF"] == "exact"]
    both = [t for t in ts if rows[t]["cR"] == "exact" and rows[t]["cF"] == "exact"]
    floor = [t for t in ts if rows[t]["cR"] == "exact" and rows[t]["cF"] == "paced"]
    s = {"ts": ts, "rows": rows, "exR": exR, "exF": exF, "both": both, "floor": floor,
         "P": P, "medR": median([P[t][0]["ratio"] for t in ts]), "medF": median([P[t][1]["ratio"] for t in ts]),
         "minR": min([P[t][0]["ratio"] for t in ts], default=None), "maxR": max([P[t][0]["ratio"] for t in ts], default=None),
         "minF": min([P[t][1]["ratio"] for t in ts], default=None), "maxF": max([P[t][1]["ratio"] for t in ts], default=None),
         "med_speedup": median([rows[t]["speedup"] for t in both]) if both else None,
         "lowest5": sorted(ts, key=lambda t: (P[t][0]["ratio"], t))[:5], "tripwire": None}
    if key == "capricorn":
        tw = [t for t in ts if 185 <= t <= 200]
        if tw:
            s["tripwire"] = (tw, Fraction(sum(P[t][0]["ratio"] for t in tw), len(tw)), Fraction(sum(P[t][1]["ratio"] for t in tw), len(tw)))
    return s


def num(x):
    return "-" if x is None else (str(x.numerator) if isinstance(x, Fraction) and x.denominator == 1 else (dec(x, 1) if isinstance(x, Fraction) else str(x)))


# ---------------------------------------------------------------------------------------------------------------- validity
def run_grammar(path):
    r = subprocess.run(["bash", GRAMMAR, path], capture_output=True, text=True)
    m = re.search(r"checked=(\d+) rejected=(\d+)", r.stdout)
    return (int(m.group(1)), int(m.group(2))) if m else (0, 0), (r.stdout + r.stderr).strip()


def expected_identity():
    named = None
    for l in open(os.path.join(REPO, "reference", "README.md"), encoding="utf-8"):
        m = re.match(r"^\*\*Named commit: `([0-9a-f]*)`", l)
        if m:
            named = m.group(1)
            break
    hal = next(l.strip() for l in open(HALFILE, encoding="utf-8") if l.strip() and not l.startswith("#"))
    pre = []
    for l in open(os.path.join(REPO, "reference", "MANIFEST.sha256"), encoding="utf-8"):
        h, f = l.split()
        if f.startswith("corrections/") and f.endswith(".patch"):
            pre.append((f, h[:8]))
    nm = len([x for x in os.listdir(os.path.join(REPO, "reference", "src", "machine"))])
    ni = len([x for x in os.listdir(os.path.join(REPO, "reference", "include", "aminds"))])
    return named, hal, ",".join(h for _, h in sorted(pre)), nm, ni


def check_identity(path):
    """-> None if the identity proof holds, else the reason"""
    if not path:
        return "no --identity-proof given"
    if not os.path.isfile(path):
        return "the identity proof %s does not exist" % path
    txt = open(path, encoding="utf-8", errors="replace").read()
    if "IDENTITY: FAIL" in txt or "[FAIL]" in txt:
        return "the identity proof %s holds a FAIL line" % path
    named, hal, pre, nm, ni = expected_identity()
    for l in txt.splitlines():
        m = IDLINE.match(l)
        if m:
            got = (m.group(1), m.group(2), m.group(3), int(m.group(4)), int(m.group(5)))
            want = (named, hal, pre, nm, ni)
            if got != want:
                return "the IDENTITY line %r differs from the expected named=%s hal=%s patches=%s machine_files=%d include_files=%d" % ((l,) + want)
            return None
    return "the identity proof %s has no 'IDENTITY: PASS named=... manifest=ok' line" % path


def evaluate(paths, identity=None, firmware=None, out=print, grammar=True):
    """-> exit code"""
    caps = [parse_capture(p) for p in paths]
    stop_f, invalid = [], []
    out("=== R0540 Reference baseline sitting rule: %d capture(s) ===" % len(caps))
    for c in caps:
        c["role"], c["title"] = None, None
        if c["name"] is None:
            stop_f.append("%s: no banner - an EMPTY capture or a boot that printed nothing (a STOP, never repeated)" % c["path"])
            continue
        if len(c["banners"]) > 1:
            stop_f.append("V2b %s: %d banners - a reboot inside the capture (a STOP, never repeated)" % (c["path"], len(c["banners"])))
        c["role"] = NAMES.get(c["name"])
        if c["role"] is None:
            invalid.append("V2 %s: image name %r is neither r0540-bench-r nor r0540-bench-f (a wrong image)" % (c["path"], c["name"]))
        c["title"] = title_of(c["disk"])
        if c["title"] is None:
            invalid.append("V2 %s: disk=%r is none of the three titles (a wrong diskette)" % (c["path"], c["disk"]))
        elif c["disk"] != DISK[c["title"]]:
            invalid.append("V2 %s: disk=%r is not the recipe's name %r (a wrong image)" % (c["path"], c["disk"], DISK[c["title"]]))
        if c["warn"] or c["fatal"]:
            stop_f.append("%s: WARNING x%d / FATAL x%d in the capture (a STOP, never repeated)" % (c["path"], c["warn"], c["fatal"]))
        if not c["status"]:
            stop_f.append("%s: a banner and no status line - a hang before the first status line (a STOP, never repeated)" % c["path"])
    byt = {}
    for c in caps:
        if c["role"] and c["title"]:
            byt.setdefault(c["title"], {}).setdefault(c["role"], []).append(c)
    for k, _, _, _ in TITLES:
        for r in ("R", "F"):
            n = len(byt.get(k, {}).get(r, []))
            if n != 1:
                invalid.append("V2 title %s arm %s: %d capture(s), want exactly 1" % (k, r, n))
    V = {}
    # V1
    v1 = []
    for c in caps:
        if not (c["role"] and c["title"] and c["status"]):
            continue
        stop = STOP[c["title"]]
        ts = [t for t, _ in c["status"]]
        last = max(ts)
        if last < stop:
            invalid.append("V1 %s: the capture ends at t=%ds, before its stop t=%ds (capture damage or an interrupted run: repeated)" % (c["path"], last, stop))
            v1.append(c["path"])
        gaps = [(a, b) for a, b in zip(ts, ts[1:]) if b - a != 5]
        if gaps or ts[0] % 5:
            invalid.append("V1 %s: the status t values do not run in steps of 5 with no gap (first break %s)" % (c["path"], gaps[0] if gaps else ts[0]))
            v1.append(c["path"])
        if c["t_dups"]:
            invalid.append("V1 %s: %d duplicate status line(s)" % (c["path"], c["t_dups"]))
            v1.append(c["path"])
        if grammar:
            (nchk, nrej), msg = run_grammar(c["path"])
            if nchk and nrej == nchk:
                stop_f.append("V1 %s: the grammar rejects EVERY status line (%d of %d): not damage - the HAL prints something the source reading "
                              "did not say (R-REF-LINE; a STOP with a finding): %s" % (c["path"], nrej, nchk, msg.split("\n")[0][:160]))
                v1.append(c["path"])
            elif nrej:
                invalid.append("V1 %s: %d of %d status line(s) rejected by the grammar - a lost byte, capture damage (repeated, never repaired): %s" % (
                    c["path"], nrej, nchk, msg.split("\n")[0][:160]))
                v1.append(c["path"])
    V["V1"] = not v1
    # V2 (the banner's tokens; the same disk= on both arms of a title)
    v2 = []
    for c in caps:
        if c["role"] == "R" and any(t.startswith("smp") for t in c["toks"]):
            invalid.append("V2 %s: an R banner with an smp token %s (a wrong image)" % (c["path"], c["toks"])); v2.append(c["path"])
        if c["role"] == "F":
            if "smp=on" not in c["toks"]:
                invalid.append("V2 %s: an F banner without smp=on (a wrong image)" % c["path"]); v2.append(c["path"])
            if any(t in RESEARCH for t in c["toks"]):
                invalid.append("V2 %s: an F banner with a research token %s (a wrong image)" % (c["path"], [t for t in c["toks"] if t in RESEARCH])); v2.append(c["path"])
    for k, d in byt.items():
        if len(d.get("R", [])) == 1 and len(d.get("F", [])) == 1 and d["R"][0]["disk"] != d["F"][0]["disk"]:
            invalid.append("V2 %s: the two arms carry different disk= (%r, %r)" % (k, d["R"][0]["disk"], d["F"][0]["disk"])); v2.append(k)
    V["V2"] = not v2 and not [m for m in invalid if m.startswith("V2")]
    # V3
    v3 = []
    for c in caps:
        if c["role"] == "F":
            bad = []
            if c["g6"] != 1:
                bad.append("%d G6 line(s), want exactly 1 (with core0-fp=ok)" % c["g6"])
            if c["smp_lines"] != c["g6"]:
                bad.append("%d [SMP] line(s) that are not a G6 line" % (c["smp_lines"] - c["g6"]))
            nos = [t for t, l in c["status"] if " smp=3/3 " not in l + " "]
            if nos:
                bad.append("status line(s) without ' smp=3/3' (first t=%d)" % nos[0])
            if bad:
                stop_f.append("V3 %s: %s - a STOP with a finding (R-C0-EL3FP's signatures; never repeated)" % (c["path"], "; ".join(bad))); v3.append(c["path"])
        elif c["role"] == "R":
            bad = []
            if c["smp_lines"]:
                bad.append("%d [SMP] line(s)" % c["smp_lines"])
            if any(" smp=" in l for _, l in c["status"]):
                bad.append("an ' smp=' field in a status line")
            if bad:
                invalid.append("V3 %s: an R capture with %s (the Reference has no SMP code: a wrong image)" % (c["path"], "; ".join(bad))); v3.append(c["path"])
    V["V3"] = not v3
    # V4
    v4 = []
    for c in caps:
        nz = [t for t, l in c["status"] if " throttled=0x00000000" not in l]
        if nz:
            invalid.append("V4 %s: throttled not 0x00000000 (or the health query failed) at t=%s (a non-deterministic cause: repeated)" % (
                c["path"], ",".join(map(str, nz[:6])))); v4.append(c["path"])
    V["V4"] = not v4
    # V6
    idr = check_identity(identity)
    if idr:
        stop_f.append("V6 %s (a STOP with a finding)" % idr)
    V["V6"] = idr is None
    for k in ("V1", "V2", "V3", "V4"):
        out("  %s %s" % (k, "holds" if V[k] else "FAILS"))
    out("  V5 %s" % (("start4.elf and no armstub*.bin, stated by Francesco: \"%s\" (printed, not checkable here)" % firmware) if firmware else "NOT STATED (start4.elf and no armstub*.bin: Francesco's statement is missing)"))
    out("  V6 %s" % ("holds: %s" % identity if V["V6"] else "FAILS"))
    out("  (not checkable here: whether each R boot reached its title on screen - Francesco's report; one that did not is a STOP with a finding)")
    for m in stop_f:
        out("  [STOP] " + m)
    for m in invalid:
        out("  [INVALID] " + m)
    rc = EXIT_OK
    if stop_f:
        out("VERDICT: STOP WITH A FINDING (ADR-0079 D11): never repeated - the machine is deterministic and a repeat would hide the evidence; "
            "the session is told; nothing below is read as a result.")
        rc = EXIT_STOP
    elif invalid:
        out("VERDICT: INVALID BOOT: repeat the boot(s) named above (capture damage, a wrong image or diskette, or throttling); nothing is read as a result.")
        rc = EXIT_INVALID
    else:
        for k, name, _, stop in TITLES:
            R = windows_of(byt[k]["R"][0], stop)
            F = windows_of(byt[k]["F"][0], stop)
            report_title(k, name, stop, R, F, out)
        out("")
        out("VERDICT: VALID - the six captures are read%s; the tables above are the Reference baseline's numbers." % ("" if firmware else " (V5 NOT STATED)"))
    out(NOT_JUDGED)
    return rc


def report_title(k, name, stop, R, F, out):
    s = summarise(k, R, F)
    out("")
    out("--- %s (%s, stop t=%ds): valid windows R=%d F=%d, common %d; exact R %d, exact F %d, both exact %d, floor (R exact, F paced) %d" % (
        name, k, stop, len(R), len(F), len(s["ts"]), len(s["exR"]), len(s["exF"]), len(s["both"]), len(s["floor"])))
    out("    t     ratio R/F  late/fields R  late/fields F  class R/F      T_R      T_F  max_step R/F   temp_mC R/F    F cpf / ipf / bpf / lpf    speedup")
    for t in s["ts"]:
        (a, b), r = s["P"][t], s["rows"][t]
        pf = per_f(b)
        fpm = "void" if pf is None else "%s / %s / %s / %s" % (dec(pf["cpf"], 1), dec(pf["ipf"], 1), dec(pf["bpf"], 3), dec(pf["lpf"], 2))
        out("    t=%-4d %3d/%-3d %6d/%-6d  %6d/%-6d  %s/%s  %7s  %7s  %6d/%-6d  %6d/%-6d  %-26s %s" % (
            t, a["ratio"], b["ratio"], a["late"], a["fields"], b["late"], b["fields"], r["cR"], r["cF"],
            "-" if r["T_R"] is None else r["T_R"], "-" if r["T_F"] is None else r["T_F"], a["max_step"], b["max_step"], a["temp"], b["temp"], fpm, r["label"]))
    out("    ratio_R median %s min %s max %s; ratio_F median %s min %s max %s (over the %d common windows)" % (
        num(s["medR"]), num(s["minR"]), num(s["maxR"]), num(s["medF"]), num(s["minF"]), num(s["maxF"]), len(s["ts"])))
    if not s["ts"]:
        out("    no common window")
    elif not s["exR"]:
        out("    no speedup figure: R paced in every common window")
    elif s["both"]:
        out("    median speedup (new over Reference, ratio_F / ratio_R) over the %d window(s) where both arms are exact: %s" % (len(s["both"]), dec(s["med_speedup"], 3)))
    else:
        out("    no window where both arms are exact: no median speedup (%d floor window(s), in the table)" % len(s["floor"]))
    out("    the five lowest ratio_R windows: %s" % ", ".join("t=%d (%d)" % (t, s["P"][t][0]["ratio"]) for t in s["lowest5"]))
    if k == "capricorn":
        if s["tripwire"]:
            tw, mR, mF = s["tripwire"]
            out("    mean ratio over t=185-200 (the tripwire's phase; the speedup denominator of D7; D5's stop is absolute, class P's T <= 96,450, and uses "
                "no Reference denominator): R %s F %s over %d window(s) %s" % (dec(mR, 2), dec(mF, 2), len(tw), tw))
        else:
            out("    mean ratio over t=185-200: no common window in that range")


# ---------------------------------------------------------------------------------------------------------------- the selftest
def status_line(arm, t, w):
    """one synthetic status line in the arm's grammar (section 1; F: R0539's observed line)"""
    fields, late = w.get("fields", 250), w.get("late", w.get("fields", 250))
    vs = " vs: off" if w.get("vs_late") is None else " vs: period_us=20000 flips=250 resyncs=0 late=%d max_late_us=12 replaced=0 long_waits=0" % w["vs_late"]
    aw = (" aw: fields=%d fill_min=212 rs_step=64225..66847 lead_min_us=-6243864 late=%d" % (fields, late)) if fields else " aw: fields=0 fill_min=none rs_step=none lead_min_us=none late=0"
    head = "[R0449 KS] t=%ds frame=%d pc=$00040218 dmacon=$07FF bplcon0=$0200 color00=$0EFF ratio=%d max_step_cck=%d dsk_overflows=0 dsk_underruns=0 dsk=m1c44s0d0a0l$4000 chng=0 gen=0" % (
        t, t * 50, w.get("ratio", 100), w.get("max_step", 19391))
    if arm == "F":
        p = w.get("pmu", {"inst": 13293333507, "cyc": 7428444900, "brmis": 35706045, "brpred": 3007453218, "l1d": 9866740})
        head += (" pmu=void" if p is None else " pmu: inst=%d cyc=%d brmis=%d brpred=%d l1d=%d ipc_x100=178 w=39/0/15/0/9/0" % (p["inst"], p["cyc"], p["brmis"], p["brpred"], p["l1d"]))
        head += w.get("smp", " smp=3/3 wk=3/2/1")
    kb = " kbd_present=false kbd_bad_sync=0 kbd_bad_frame=0 kbd_seq_gaps=0 uart_rx_overruns=0" + (" in_refused=0" if arm == "F" else "") + " kbd_packets=0"
    wt = " wt_commits=0 wt_sectors=0 wt_failures=0 wt_max_stop_us=0 wt_first_stop_us=0 wt_last_stop_us=0 wt_long_stops=0 tx_stalls=0 tx_max_fill=2463"
    pres = " pres_inline=0 pres_peak=199/706" if arm == "F" else ""
    return head + " fifo_empty_drains=0 max_drain_gap_us=19321" + vs + aw + kb + wt + pres + w.get("extra", "") + " throttled=0x%08X temp_mC=%d" % (w.get("thr", 0), w.get("temp", 38909))


def capture_text(arm, key, wins=None, stop=None, name=None, disk=None, g6=1, extra_smp=0, smp_tok=None, research=False, second_banner=False,
                 warn=False, upto=None, skip_t=(), damage_t=None, all_extra=None, smp_status=None, header=False):
    stop = STOP[key] if stop is None else stop
    nm = name or ("r0540-bench-r" if arm == "R" else "r0540-bench-f")
    cfg = "layout=default kickstart=yes music=on stages=off"
    if arm == "F" or smp_tok:
        cfg += " " + (smp_tok or "smp=on")
    if research:
        cfg += " smp-bar=on"
    cfg += " disk=" + (disk or DISK[key])
    L = ["# R0540 synthetic capture (a committed copy's provenance header: skipped)"] if header else []
    L += ["picocom v3.1", "", "=== Aminds IMAGE: %s [%s] ===" % (nm, cfg), "=== Aminds R0374 - Target Configuration ===",
          "[BOOT] 3 building translation tables, enabling MMU + D-cache + I-cache", "[BOOT] 4 MMU and caches ENABLED - this line came through the new mapping"]
    if arm == "F":
        L += ["[SMP] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=6/5/5"] * g6
        L += ["[SMP] refused: already-released"] * extra_smp
    if arm == "R" and extra_smp:
        L += ["[SMP] refused: already-released"] * extra_smp
    L += ["[BOOT] 5 C environment live, machine model linked", "[R0449 KS] LED: CIA-A PA1 pin=1 at reset"]
    if warn:
        L.append("[R0463] storage: WARNING something")
    last = (stop + 5) if upto is None else upto
    for t in range(5, last + 1, 5):
        if t in skip_t:
            continue
        w = dict((wins or {}).get(t, {}))
        if all_extra:
            w["extra"] = all_extra
        if smp_status and arm == "F":
            w["smp"] = smp_status
        l = status_line(arm, t, w)
        if damage_t == t:
            l = l.replace(" max_step_cck=", " max_stepcck=", 1)
        L.append(l)
        if t == 60:
            L.append("[R0454 KS] audio delivery window: fields=250")
    if second_banner:
        L.append("=== Aminds IMAGE: %s [%s] ===" % (nm, cfg))
    return "\n".join(L) + "\n"


def selftest():
    tmp = tempfile.mkdtemp(prefix="r0540_st.")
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

    named, hal, pre, nm_, ni_ = expected_identity()
    idgood = os.path.join(tmp, "identity_good.out")
    open(idgood, "w").write("[PASS] stage 4: ...\nIDENTITY: PASS named=%s hal=%s patches=%s machine_files=%d include_files=%d manifest=ok\n" % (named, hal, pre, nm_, ni_))

    def ex(ratio, fields=250, late=None, **kw):
        d = {"ratio": ratio, "fields": fields, "late": fields if late is None else late}
        d.update(kw)
        return d

    def allw(key, w, upto=None):
        stop = STOP[key]
        return {t: dict(w) for t in range(5, (upto or stop + 5) + 1, 5)}

    SPEC = [("1", "R", "sota"), ("2", "F", "sota"), ("3", "F", "capricorn"), ("4", "R", "capricorn"), ("5", "R", "wb13"), ("6", "F", "wb13")]

    def sitting(over=None, files=None, identity=idgood, firmware="start4.elf del 18/06/2026, nessun armstub", only_paths=None):
        """-> (exit code, output lines). over: {boot: capture_text kwargs}; files: {boot: file name}"""
        over = over or {}
        paths = []
        for b, arm, key in SPEC:
            kw = dict(over.get(b, {}))
            if "text" in kw:
                txt = kw["text"]
            else:
                kw.setdefault("wins", allw(key, ex(90) if arm == "R" else ex(80)))
                txt = capture_text(arm, key, **kw)
            p = os.path.join(tmp, (files or {}).get(b, "r0540_%s_%s_%s.log" % (b, arm.lower(), key)))
            open(p, "w").write(txt)
            paths.append(p)
        o = []
        rc = evaluate(only_paths or paths, identity=identity, firmware=firmware, out=o.append)
        for p in paths:
            os.remove(p)
        return rc, o

    def line_t(o, t):
        return next((l for l in o if re.match(r"^\s+t=%d\s" % t, l)), "")

    # ---- C1: a clean set of six (every window late == fields on both arms): exit 0, R 90 / F 80 -> 0.889, T_R 107,167
    rc, o = sitting()
    case("C1 a clean set of six: exit 0", rc == 0, "rc %d: %s" % (rc, [l for l in o if "[" in l][:3]))
    case("C1 the speedup is ratio_F / ratio_R = 80/90 = 0.889 (new over Reference)", "speedup 0.889" in line_t(o, 30) and "floor" not in line_t(o, 30), line_t(o, 30))
    case("C1 T_R = 100 x 96,450 / 90 = 107,167 (nearest integer)", " 107167 " in line_t(o, 30), line_t(o, 30))
    case("C1 T_F = 100 x 96,450 / 80 = 120,563 (half up)", T_of(80) == 120563 and " 120563 " in line_t(o, 30))
    case("C1 the median speedup over the both-exact windows is printed, 0.889", any("over the 31 window(s) where both arms are exact: 0.889" in l for l in o))
    case("C1 the Capricorn One tripwire mean over t=185-200 is printed (4 windows)", any("mean ratio over t=185-200" in l and "R 90.00 F 80.00 over 4 window(s)" in l for l in o))
    expect_last = ("NOT JUDGED: no pass bar (ADR-0079 D7.4, Q6, Q7 (a)); these are the milestone's denominators; R and F are two images, one build per "
                   "arm per title, so each ratio and speedup carries the 6.3 % " + "layout lottery of R0460 and it is not cancelled here (ADR-0079 D7.5); "
                   "R0538 R7's context line is replaced, not judged.")
    case("C1 the last line is the NOT JUDGED line, layout lottery included (pinned)", o[-1] == expect_last, o[-1][:120])
    case("C1 the five lowest ratio_R windows are listed", any(l.strip().startswith("the five lowest ratio_R windows: t=30 (90), t=35 (90)") for l in o))
    # ---- C2: classification by late == fields, never by ratio
    case("C2 late == fields is exact, late = fields - 1 is paced", klass(ex(90)) == "exact" and klass(ex(90, late=249)) == "paced" and klass(ex(105)) == "exact")
    r = row_of(ex(105), ex(110))
    case("C2 R late == fields with ratio 105 is EXACT: T_R 91,857 and speedup 110/105 = 1.048", r["cR"] == "exact" and r["T_R"] == 91857 and r["label"] == "speedup 1.048", str(r))
    r = row_of(ex(90, late=200), ex(110))
    case("C2 R late < fields with ratio 90 is PACED: 'R paced: no speedup', no T_R, no speedup value", r["cR"] == "paced" and r["T_R"] is None and r["speedup"] is None and r["label"] == "R paced: no speedup", str(r))
    r = row_of(ex(95), ex(100, late=100))
    case("C2 R exact, F paced: the speedup marked 'F paced: floor' (1.053), no T_F", r["label"] == "speedup 1.053 F paced: floor" and r["T_F"] is None and r["cF"] == "paced", str(r))
    r = row_of(ex(95, late=10), ex(100, late=100))
    case("C2 both paced: nothing printed", r["label"] == "-" and r["speedup"] is None and r["T_R"] is None, str(r))
    winsR = allw("sota", ex(90))
    winsF = allw("sota", ex(80))
    winsR[30], winsF[30] = ex(105), ex(110)
    winsR[35], winsF[35] = ex(90, late=200), ex(110)
    winsR[40], winsF[40] = ex(95), ex(100, late=100)
    winsR[45], winsF[45] = ex(95, late=10), ex(100, late=100)
    winsR[50] = ex(90, late=249)
    rc, o = sitting({"1": {"wins": winsR}, "2": {"wins": winsF}})
    case("C2 in the sitting: exit 0", rc == 0, "rc %d" % rc)
    case("C2 t=30: R ratio 105 with late == fields is exact, T_R 91857, speedup 1.048", "exact/exact" in line_t(o, 30) and "91857" in line_t(o, 30) and "speedup 1.048" in line_t(o, 30), line_t(o, 30))
    case("C2 t=35: R paced prints 'R paced: no speedup' and no T_R", line_t(o, 35).rstrip().endswith("R paced: no speedup") and "paced/exact" in line_t(o, 35) and re.search(r"paced/exact\s+-\s", line_t(o, 35)) is not None, line_t(o, 35))
    case("C2 t=40: R exact, F paced prints 'F paced: floor'", line_t(o, 40).rstrip().endswith("speedup 1.053 F paced: floor"), line_t(o, 40))
    case("C2 t=45: both paced prints nothing", line_t(o, 45).rstrip().endswith(" -") and "speedup" not in line_t(o, 45) and "R paced" not in line_t(o, 45), line_t(o, 45))
    case("C2 t=50: late = fields - 1 is paced", "paced/exact" in line_t(o, 50) and "R paced: no speedup" in line_t(o, 50), line_t(o, 50))
    case("C2 the summary counts: exact R 28, exact F 29, both exact 27, floor 1", any("exact R 28, exact F 29, both exact 27, floor (R exact, F paced) 1" in l for l in o))
    # ---- C2b: a title whose R windows are all paced
    rc, o = sitting({"1": {"wins": allw("sota", ex(90, late=100))}})
    sota_rows = [l for l in o if re.match(r"^\s+t=\d+\s", l)][:31]
    case("C2b all R windows paced: every row prints 'R paced: no speedup'", len(sota_rows) == 31 and all(l.rstrip().endswith("R paced: no speedup") for l in sota_rows), str(sota_rows[:1]))
    case("C2b ... the summary prints 'no speedup figure: R paced in every common window' and no median speedup for that title",
         any("no speedup figure: R paced in every common window" in l for l in o) and sum("median speedup" in l for l in o) == 2)
    mix = allw("sota", ex(90, late=100))
    mix[100], mix[105], mix[110] = ex(90), ex(100), ex(120)
    s = summarise("sota", windows_of(parse_text(capture_text("R", "sota", mix)), 180), windows_of(parse_text(capture_text("F", "sota", allw("sota", ex(100)))), 180))
    case("C2b a mix: the median speedup is over the exact R windows only (100/90, 100/100, 100/120 -> 1.000)", s["both"] == [100, 105, 110] and s["med_speedup"] == 1, str(s["med_speedup"]))
    # ---- C3: alignment by t, not index; t < 30 and t > stop excluded
    rampR = {t: ex(60 + t // 5) for t in range(5, 186, 5)}
    rampF = {t: ex(70 + t // 5) for t in range(5, 186, 5)}
    rampR[60] = ex(70, fields=0)                      # a window without fields: not valid, the others stay aligned by t
    R_ = windows_of(parse_text(capture_text("R", "sota", rampR)), 180)
    F_ = windows_of(parse_text(capture_text("F", "sota", rampF)), 180)
    P_ = aligned(R_, F_)
    case("C3 alignment by t: a window missing from R (fields=0) is missing from the common set, t=65 pairs R 73 with F 83",
         60 not in P_ and 65 in P_ and row_of(*P_[65])["speedup"] == Fraction(83, 73))
    rc, o = sitting({"1": {"wins": rampR}, "2": {"wins": rampF}})
    case("C3 ... and in the sitting's table, t=65 reads 73/83, speedup 1.137", re.search(r"t=65\s+73/83\s", line_t(o, 65)) is not None and "speedup 1.137" in line_t(o, 65), line_t(o, 65))
    case("C3 windows t < 30 are excluded (the warm-up): no t=25 row, the first is t=30", line_t(o, 25) == "" and line_t(o, 30) != "")
    case("C3 windows t > stop are excluded: no t=185 row for State of the Art (the capture runs to 185)", not any(re.match(r"^\s+t=185\s", l) for l in o[:o.index(next(l for l in o if l.startswith("--- Capricorn")))]))
    case("C3 the common windows of State of the Art are 30 (31 minus the fields=0 window)", any(l.startswith("--- State of the Art") and "common 30;" in l for l in o))
    # ---- C4: the late= of a vs: block is not read; the aw: one is
    vsw = allw("sota", ex(80, vs_late=7))
    rc, o = sitting({"2": {"wins": vsw}, "1": {"wins": allw("sota", ex(90, vs_late=3))}})
    case("C4 a calibrated vs: block (late=7 / late=3) earlier in the line is not read: both arms exact, speedup 0.889", rc == 0 and "exact/exact" in line_t(o, 30) and "speedup 0.889" in line_t(o, 30), line_t(o, 30))
    case("C4 window_of reads the aw: late", window_of(status_line("F", 30, ex(80, vs_late=7)))["late"] == 250)
    # ---- C5: validity: throttled, incomplete, gap, a lost byte, every line rejected
    thrw = allw("capricorn", ex(90))
    thrw[60] = ex(90, thr=0x50005)
    rc, o = sitting({"4": {"wins": thrw}})
    case("C5 one window with throttled non-zero: V4, an INVALID boot (exit 1)", rc == 1 and any("V4" in l and "[INVALID]" in l for l in o), "rc %d" % rc)
    rc, o = sitting({"5": {"upto": 195}})
    case("C5 a capture that ends before its stop: V1, exit 1", rc == 1 and any("V1" in l and "before its stop" in l for l in o), "rc %d" % rc)
    rc, o = sitting({"6": {"skip_t": (100,)}})
    case("C5 a gap in t: V1, exit 1", rc == 1 and any("V1" in l and "steps of 5" in l for l in o), "rc %d" % rc)
    rc, o = sitting({"1": {"damage_t": 90}})
    case("C5 one status line with a lost byte: V1 capture damage, exit 1", rc == 1 and any("V1" in l and "1 of 31 status line(s) rejected" in l for l in o), "rc %d %s" % (rc, [l for l in o if "V1" in l]))
    rc, o = sitting({"4": {"all_extra": " foo=1"}})
    case("C5 EVERY status line rejected: not damage, a STOP with a finding (R-REF-LINE), exit 3", rc == 3 and any("EVERY status line" in l and "R-REF-LINE" in l for l in o), "rc %d" % rc)
    case("C5 ... the last line is still the NOT JUDGED line", o[-1] == expect_last)
    # ---- C6: roles from the banner, not the file name
    rc, o = sitting(files={"1": "r0540_1_f_sota.log", "2": "r0540_2_r_sota.log", "3": "r0540_3_r_capricorn.log", "4": "r0540_4_f_capricorn.log"})
    case("C6 two pairs of captures with swapped file names are read by their banners: exit 0, speedup 0.889", rc == 0 and "speedup 0.889" in line_t(o, 30), "rc %d" % rc)
    rc, o = sitting({"5": {"name": "r0540-bench-x"}})
    case("C6 an image name other than -r/-f: V2, exit 1", rc == 1 and any("V2" in l and "r0540-bench-x" in l for l in o), "rc %d" % rc)
    rc, o = sitting({"6": {"disk": "Wb13_1.adf.bak"}})
    case("C6 two arms of a title with different disk=: V2, exit 1", rc == 1 and any("V2" in l and "different disk=" in l for l in o), "rc %d" % rc)
    rc, o = sitting({"3": {"second_banner": True}})
    case("C6 a second banner: V2b, a STOP (exit 3)", rc == 3 and any("V2b" in l for l in o), "rc %d" % rc)
    # ---- C7: G6 and smp on F; SMP on R
    for label, kw in (("without a G6 line", {"g6": 0}), ("with two G6 lines", {"g6": 2}), ("with ' smp=2/3' on its status lines", {"smp_status": " smp=2/3 wk=3/2/-"}),
                      ("with another [SMP] line", {"extra_smp": 1})):
        rc, o = sitting({"2": kw})
        case("C7 an F capture %s: V3, a STOP (exit 3)" % label, rc == 3 and any("V3" in l and "[STOP]" in l for l in o), "rc %d" % rc)
    nofp = capture_text("F", "sota", allw("sota", ex(80))).replace("core0-fp=ok", "core0-fp=BAD")
    rc, o = sitting({"2": {"text": nofp}})
    case("C7 an F capture whose G6 line lacks core0-fp=ok: V3, a STOP (exit 3)", rc == 3 and any("V3" in l and "0 G6" in l for l in o), "rc %d" % rc)
    rc, o = sitting({"1": {"extra_smp": 1}})
    case("C7 an R capture with an [SMP] line: V3, exit 1", rc == 1 and any("V3" in l and "R capture" in l for l in o), "rc %d" % rc)
    rc, o = sitting({"5": {"smp_tok": "smp=on"}})
    case("C7 an R capture whose banner has an smp token: V2, exit 1", rc == 1 and any("V2" in l and "smp token" in l for l in o), "rc %d" % rc)
    rc, o = sitting({"3": {"research": True}})
    case("C7 an F capture whose banner has a research token: V2, exit 1", rc == 1 and any("research token" in l for l in o), "rc %d" % rc)
    # ---- C8: WARNING, FATAL, empty, hang before the first status line
    rc, o = sitting({"4": {"warn": True}})
    case("C8 a WARNING: a STOP (exit 3)", rc == 3 and any("WARNING x1" in l for l in o), "rc %d" % rc)
    rc, o = sitting({"5": {"text": capture_text("R", "wb13", allw("wb13", ex(90))).replace("[BOOT] 5 C environment", "[BOOT] FATAL C environment")}})
    case("C8 a FATAL: a STOP (exit 3)", rc == 3 and any("FATAL x1" in l for l in o), "rc %d" % rc)
    rc, o = sitting({"3": {"text": ""}})
    case("C8 an empty capture: a STOP (exit 3)", rc == 3 and any("EMPTY capture" in l for l in o), "rc %d" % rc)
    rc, o = sitting({"4": {"upto": 0}})
    case("C8 a banner and no status line (a hang before the first one): a STOP (exit 3)", rc == 3 and any("hang before the first status line" in l for l in o), "rc %d" % rc)
    # ---- C9: the identity proof
    rc, o = sitting(identity=None)
    case("C9 --identity-proof missing: V6, a STOP (exit 3)", rc == 3 and any("V6" in l and "[STOP]" in l for l in o), "rc %d" % rc)
    idfail = os.path.join(tmp, "identity_fail.out")
    open(idfail, "w").write("[FAIL] stage 4: diff -r src/machine: the extract differs from reference/src/machine\nIDENTITY: FAIL\n")
    rc, o = sitting(identity=idfail)
    case("C9 an identity proof with IDENTITY: FAIL: V6, a STOP", rc == 3 and any("V6" in l and "FAIL line" in l for l in o), "rc %d" % rc)
    idother = os.path.join(tmp, "identity_other.out")
    open(idother, "w").write("IDENTITY: PASS named=%s hal=%s patches=%s machine_files=%d include_files=%d manifest=ok\n" % (named, hal, "00000000,11111111", nm_, ni_))
    rc, o = sitting(identity=idother)
    case("C9 an identity proof with other patch hashes: V6, a STOP", rc == 3 and any("V6" in l and "differs" in l for l in o), "rc %d" % rc)
    rc, o = sitting(firmware=None)
    case("C9 no firmware note: exit 0, 'V5 NOT STATED' printed and on the verdict line", rc == 0 and any("V5 NOT STATED" in l for l in o) and any(l.startswith("VERDICT") and "V5 NOT STATED" in l for l in o))
    rc, o = sitting({"1": {"header": True}, "2": {"header": True}})
    case("C9 a committed copy's '# ' provenance header is skipped: exit 0", rc == 0, "rc %d" % rc)
    # ---- C10: medians, pmu=void
    case("C10 median of an odd count (3, 1, 2) is 2", median([3, 1, 2]) == 2)
    case("C10 median of an even count (4, 1, 3, 2) is 5/2", median([4, 1, 3, 2]) == Fraction(5, 2))
    vw = allw("sota", ex(80))
    vw[70] = ex(80, pmu=None)
    rc, o = sitting({"2": {"wins": vw}})
    case("C10 a pmu=void F window is read: exit 0, its cpf/ipf/bpf/lpf printed 'void' (absent), never 0",
         rc == 0 and " void " in line_t(o, 70) and " 0.0 / " not in line_t(o, 70) and per_f(window_of(status_line("F", 70, ex(80, pmu=None)))) is None, line_t(o, 70))
    case("C10 a counted F window prints cpf = cyc / fields (7428444900 / 250 = 29713779.6)", "29713779.6 / " in line_t(o, 75), line_t(o, 75))
    # ---- usage
    r = subprocess.run([sys.executable, "-I", "-B", os.path.abspath(__file__), idgood], capture_output=True, text=True)
    case("usage: fewer than six captures is exit 2", r.returncode == 2, "rc %d" % r.returncode)
    print("%d case(s), %d failed" % (n[0], len(fails)))
    return 1 if fails else 0


def parse_text(txt):
    fd, p = tempfile.mkstemp(prefix="r0540_pc.")
    os.close(fd)
    open(p, "w").write(txt)
    try:
        return parse_capture(p)
    finally:
        os.remove(p)


def main(argv):
    if argv == ["--selftest"]:
        return selftest()
    identity, firmware, outf, paths = None, None, None, []
    i = 0
    while i < len(argv):
        a = argv[i]
        if a in ("--identity-proof", "--firmware-note", "--out") and i + 1 < len(argv):
            if a == "--identity-proof":
                identity = argv[i + 1]
            elif a == "--firmware-note":
                firmware = argv[i + 1]
            else:
                outf = argv[i + 1]
            i += 2
            continue
        paths.append(a)
        i += 1
    if len(paths) != 6 or not all(os.path.isfile(p) for p in paths):
        print(__doc__.split("Validity first")[0].strip())
        print("usage: reference_sitting_rule.py [--identity-proof FILE] [--firmware-note TEXT] [--out FILE] CAPTURE x6 | --selftest")
        return EXIT_USAGE
    lines = []

    def out(s):
        print(s)
        lines.append(s)
    rc = evaluate(paths, identity=identity, firmware=firmware, out=out)
    if outf:
        with open(outf, "w", encoding="utf-8") as f:
            f.write("\n".join(lines) + "\n")
    return rc


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
