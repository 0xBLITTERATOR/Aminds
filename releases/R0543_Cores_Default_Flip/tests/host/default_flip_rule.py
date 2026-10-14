#!/usr/bin/env python3
"""R0543 (ADR-0082 D5-D8, RATIFIED by Francesco 2026-10-13, "R0543: S1 a; S2 b; S3 sì; S4 MonkIsla_orig; S5 sì in blocco."; specs/cores_default_flip.md 8.4-8.7)
THE SITTING'S PASS RULE: the shipped image with the cores on (F, image C) against today's image (S), one-sided.

    python3 -I -B default_flip_rule.py benchmark CAP x6 [BENCH_IMAGES.TXT]   the six benchmark captures (S F F S S F), any order; roles and titles from the BANNERS
    python3 -I -B default_flip_rule.py w CAP7 CAP8 WALK1 WALK2 [SHA1 [SHA2]]  the write test (R0531's method): boots 7 and 8, the two walker outputs
    python3 -I -B default_flip_rule.py o CAP9 [CAP10]                         the optional boots (Bubble Bobble, MonkIsla_orig)
    python3 -I -B default_flip_rule.py --selftest                             the cases of 8.5 through BOTH readers (this script and default_flip_rule_2.sh, Perl, Math::BigRat)

R0539's machinery (releases/R0539_SMP_Flip/tests/host/flip_sitting_rule.py) with the changes the specification lists. EXACT arithmetic (fractions.Fraction): a value on a
threshold is inside it (non-strict comparisons where written <= / >=), with no floating-point residue.

Validity, evaluated first (8.4; numbering G0 4.2's; Francesco's Q6 "sì, con 99 e 1.000"):
  V1 each capture is complete to its stop time (the last status line has t >= stop), has every mandatory field on every status line, passes
     tests/check_cores_log_grammar.sh AND releases/R0539_SMP_Flip/tests/host/check_flip_grammar.sh (both unmodified, run on the capture with picocom's own text removed and the
     cut tail set aside, as R0542's rule scripts do: his D1 "R0542 seduta b: D1 a", his "R0542 riga tagliata: a.").
  V2 each F capture: banner ' smp=on' and ' smp-cores=on' and none of smp-fault-test=on, smp-bar=on, board-hash=on, cores-k=on, cores-fw=on, cores-depth=, line-profile=on; exactly
     one compact G6 line ([SMP] cores 1-3 arrived 3/3 ... core0-fp=ok ...); ' smp=3/3' on every status line; NO cores: block; ' wk=<w1>/2/1' on every status line with
     w1(t) - w1(t-5) >= 1,000 for every consecutive pair with t-5 >= 30; no WARNING, no FATAL, no [FAIL].
  V3 each S capture: no ' smp-cores=on' and no cores: block; ' wk=3/2/1' on every status line; exactly one G6 line; no WARNING / FATAL / [FAIL].
  V4 throttled=0x00000000 on every status line of every capture.   V5 the firmware: Francesco's statement, printed, not judged.
  V6 the two images of a title have equal disk= and the names r0543-bench-s / r0543-bench-f (equal length); the S image is the flip commit with one flag: the build script's cmp,
     quoted when bench_images_r0543.txt is given.
  V7 (state equality) at every t present in both captures of a title, the fields frame pc dmacon bplcon0 color00 dsk chng gen are textually identical. Exact only between images
     with the same step structure (ADR-0082 D8): S and F share it; the Reference's loop does not (the Reference-against-today pair on State of the Art reads 36/37, G0 4.3).
     The choice of these eight fields is the author's (A-Q1 (v)).
  V8 (output counters) dsk_overflows dsk_underruns fifo_empty_drains tx_stalls uart_rx_overruns wt_failures in each F window <= the same S window's; a violation caps the result at
     tier 2 (S1 = a: never tier 1), reported with the windows; not a stop, not repeated. max_drain_gap_us, lead_min_us, late, max_step_cck are printed, not judged.
What a failed V means: (a) STOP with a finding, never repeated: a hang, an empty capture or one ending at [BOOT] 3, a FATAL/WARNING/[FAIL] on any boot, a missing G6 or core0-fp=ok
on an F boot, a constant wk (or one rising by less than 1,000 a window) on an F boot, a wk that moves on an S boot, a V7 difference. (b) invalid boot, repeated: capture damage (a
lost byte, an interruption of an S capture), a wrong diskette or image name, a non-zero throttled. (c) V8: tier 2 at best. (d) n(H) < 5: undetermined, not repeated.

The tier. A window is valid when 30 <= t <= stop, 'pmu:' is present (pmu=void marks a window without counters), fields > 0, throttled = 0, in both captures of the title.
cpf = cyc/fields, ipf = inst/fields, bpf = brmis/fields, lpf = l1d/fields. H = the valid windows with ratio_S < 100 (fixed by S alone). A RUN is a maximal sequence of H whose t rises by 5; a
BLOCK is a run of 3 to 5 windows (the run itself) or each sliding set of 5 of a longer run; runs of 1-2 windows give no block. Per UNIT (H as a whole and every block):
    dR  = median_U (ratio_F - ratio_S)            eff = median_U (ratio_F)  [the effect is present iff eff >= 99]
    Hc  = the windows of U with ratio_F < 100     [F not paced: only there can a cycle cost show]
    dC, dI, dL = median_Hc (100 (x_F / x_S - 1)) for cpf, ipf, lpf   [undefined if Hc is empty]
    dcyc = median_Hc (cpf_F - cpf_S)   dm = median_Hc (bpf_F - bpf_S)   tau = 0.005 median_Hc (cpf_S)
    adverse = dR < -1.0 or (Hc non-empty and dC > 2.0)
    covered = Hc non-empty and |dI| <= 0.5 and |dL| <= 1.0 and (dm >= 0 ? 10 dm - tau <= dcyc <= 20 dm + tau : 20 dm - tau <= dcyc <= 10 dm + tau)
              [reading: "adverse via Hc" is read as "the statistics over Hc are defined", as R0539 read its own covered clause: the cause of the adversity does not matter]
    unit tier = 3 if adverse and not covered; 2 if (adverse and covered) or eff < 99; 1 otherwise.    title tier = the worst unit.    outcome = the worst title.
ONE-SIDED: a favourable difference is never a reason for tier 2 (R0539 read |dR| <= 1.0 and |dC| <= 2.0 as tier 1, so the expected gain would be tier 2). A paced F window (ratio_F = 100) cannot
show a cycle gain or cost (the governor waits), so the cycle statistics are taken over Hc only; dR and eff carry the effect.

Exit codes: 0 tier 1 (printed 'tier 1, pending his statement' on picture and sound, ADR-0082 D3); 10 tier 2 ("R0543's reading, not the decision": the session never accepts it); 11 tier 3
(STOP); 12 undetermined (n(H) < 5); 20 STOP with a finding; 21 invalid boot (repeat); 2 usage.  w: 0 PASS, 1 FAIL (a STOP with a finding), 21 INVALID.  o: 0 ok, 1 not ok.
"""
import importlib.util
import os
import re
import subprocess
import sys
import tempfile
from fractions import Fraction

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "../../../.."))
GRAMMAR_CORES = os.path.join(ROOT, "tests/check_cores_log_grammar.sh")
GRAMMAR_FLIP = os.path.join(ROOT, "releases/R0539_SMP_Flip/tests/host/check_flip_grammar.sh")
SECOND = os.path.join(HERE, "default_flip_rule_2.sh")
R0542_RULE = os.path.join(ROOT, "releases/R0542_Denise_Core1_Board/tests/host/cores_sitting_rule.py")
TITLES = {"sota": ("State of the Art", 180), "capricorn": ("Capricorn One", 205), "wb13": ("Workbench 1.3", 200)}
DISKKEY = {"sota": "State of the Art", "capricorn": "Capricorn One", "wb13": "Wb13"}
WARM = 30
MINRUN, BLOCK = 3, 5
WK_STEP = 1000                    # Francesco's 1,000 (Q6)
EFF_MIN = 99                      # Francesco's 99 (Q6)
TRIG_CCK = 57885                  # R-FQ-BOARD trigger 1: 255 lines of 227 cck
WT_FIRST = "e59b19eb1723f7853421ffb463f003e62ad7b5a536cb7d4183c72ef76d9b74b4"   # R0531's first-boot card file (recorded, not judged)
BANNER = re.compile(r"^=== Aminds IMAGE: (\S+) \[([^\]]*)\]")
G6 = re.compile(r"^\[SMP\] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=[0-9]+/[0-9]+/[0-9]+$")
STATUS = re.compile(r"^\[R0449 KS\] t=(\d+)s ")
RESEARCH = ("smp-fault-test=on", "smp-bar=on", "board-hash=on", "cores-k=on", "cores-fw=on", "line-profile=on")
V7F = ("frame", "pc", "dmacon", "bplcon0", "color00", "dsk", "chng", "gen")
V8F = ("dsk_overflows", "dsk_underruns", "fifo_empty_drains", "tx_stalls", "uart_rx_overruns", "wt_failures")
MANDATORY = V7F + V8F + ("ratio", "max_step_cck", "max_drain_gap_us", "lead_min_us", "late", "wk", "temp_mC", "throttled")

_spec = importlib.util.spec_from_file_location("r0542_cores_sitting_rule", R0542_RULE)
_r42 = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(_r42)          # R0542's picocom strip and cut-tail split, reused as they are (his D1 and "riga tagliata: a.")


# ---------------------------------------------------------------------------------------------------------------- parsing
def fld(line, key):
    m = re.search(r"(?:^| )" + re.escape(key) + r"=(\S+)", line)
    return m.group(1) if m else None


def num(line, key):
    v = fld(line, key)
    return int(v) if v is not None and re.fullmatch(r"-?\d+", v) else None


def title_of(disk):
    for k, s in DISKKEY.items():
        if s.lower() in (disk or "").lower():
            return k
    return None


def load(path):
    body, tail, pnotes = _r42.split_tail3(path)
    lines = body.split("\n")
    cap = {"path": path, "body": body, "tail": tail, "pico": pnotes, "banners": [], "name": None, "toks": [], "disk": None, "status": [], "g6": 0, "smp_lines": 0,
           "warn": 0, "fatal": 0, "fatal_lines": [], "m3": False, "m4": False, "m5": False, "t_dups": 0, "cores_block": False}
    seen = set()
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
        for k, mk in (("m3", "[BOOT] 3 "), ("m4", "[BOOT] 4 "), ("m5", "[BOOT] 5 ")):
            if l.startswith(mk):
                cap[k] = True
        if l.startswith("[SMP] "):
            cap["smp_lines"] += 1
            if G6.match(l):
                cap["g6"] += 1
        if "WARNING" in l:
            cap["warn"] += 1
        if "FATAL" in l or "[FAIL]" in l:
            cap["fatal"] += 1
            cap["fatal_lines"].append(l[:80])
        if " cores: kind=" in l:
            cap["cores_block"] = True
        ms = STATUS.match(l)
        if ms:
            t = int(ms.group(1))
            if t in seen:
                cap["t_dups"] += 1
            seen.add(t)
            cap["status"].append((t, l))
    return cap


def window_of(line):
    r = num(line, "ratio")
    f = re.search(r"aw: fields=(\d+)", line)
    th = re.search(r"throttled=0x([0-9a-fA-F]+)", line)
    pm = re.search(r"pmu: inst=(\d+) cyc=(\d+) brmis=(\d+) brpred=(\d+) l1d=(\d+)", line)
    wk = re.search(r"(?:^| )wk=(\d+)/(\d+)/(\d+)(?: |$)", line)
    w = {"ratio": r, "fields": int(f.group(1)) if f else None, "throttled": int(th.group(1), 16) if th else None, "pmu": bool(pm),
         "smp33": " smp=3/3 " in line + " ", "wk": tuple(int(x) for x in wk.groups()) if wk else None, "mscck": num(line, "max_step_cck"),
         "temp": num(line, "temp_mC")}
    if pm:
        w.update(inst=int(pm.group(1)), cyc=int(pm.group(2)), brmis=int(pm.group(3)), brpred=int(pm.group(4)), l1d=int(pm.group(5)))
    return w


def status_ok(line):
    """a status line carries every field the rule reads (a byte lost inside one is capture damage, never a window to skip)"""
    if not (re.search(r"pmu: inst=\d+ cyc=\d+ brmis=\d+ brpred=\d+ l1d=\d+", line) or " pmu=void" in line):
        return False
    if re.search(r"aw: fields=\d+", line) is None or re.search(r"throttled=0x[0-9a-fA-F]+", line) is None:
        return False
    if re.search(r"(?:^| )wk=\d+/\d+/\d+(?: |$)", line) is None:
        return False
    return all(fld(line, k) is not None for k in V7F + V8F + ("ratio", "max_step_cck", "max_drain_gap_us", "lead_min_us", "late", "temp_mC"))


def windows_of(cap, stop):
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


def stats(S, F, ts):
    """the statistics of one unit (windows ts, sorted)"""
    dR = median([Fraction(F[t]["ratio"]) - Fraction(S[t]["ratio"]) for t in ts])
    eff = median([Fraction(F[t]["ratio"]) for t in ts])
    hc = [t for t in ts if F[t]["ratio"] < 100]
    s = {"dR": dR, "eff": eff, "minF": min(F[t]["ratio"] for t in ts), "n": len(ts), "nHc": len(hc), "dC": None, "dI": None, "dL": None, "dcyc": None, "dm": None, "tau": None}
    if hc:
        rel = lambda k: median([100 * (cpf(F[t], k) / cpf(S[t], k) - 1) for t in hc])
        s["dC"], s["dI"], s["dL"] = rel("cyc"), rel("inst"), rel("l1d")
        s["dcyc"] = median([cpf(F[t], "cyc") - cpf(S[t], "cyc") for t in hc])
        s["dm"] = median([cpf(F[t], "brmis") - cpf(S[t], "brmis") for t in hc])
        s["tau"] = Fraction(5, 1000) * median([cpf(S[t], "cyc") for t in hc])
    return s


def unit_tier(s):
    """-> (tier, adverse, covered)"""
    adverse = s["dR"] < -1 or (s["nHc"] > 0 and s["dC"] > 2)
    covered = False
    if s["nHc"] > 0:
        dm, dcyc, tau = s["dm"], s["dcyc"], s["tau"]
        band = (10 * dm - tau <= dcyc <= 20 * dm + tau) if dm >= 0 else (20 * dm - tau <= dcyc <= 10 * dm + tau)
        covered = abs(s["dI"]) <= Fraction(1, 2) and abs(s["dL"]) <= 1 and band
    if adverse and not covered:
        return 3, adverse, covered
    if adverse or s["eff"] < EFF_MIN:
        return 2, adverse, covered
    return 1, adverse, covered


def runs_of(H):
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
    return "n/a" if x is None else "%.*f" % (nd, float(x))


# ---------------------------------------------------------------------------------------------------------------- validity
def run_grammar(cap):
    """both existing checkers, unmodified, on the capture with picocom's text removed and the cut tail set aside"""
    fd, p = tempfile.mkstemp(prefix="r0543_cap.")
    os.close(fd)
    try:
        open(p, "w", encoding="utf-8").write(cap["body"])
        msgs = []
        for g in (GRAMMAR_CORES, GRAMMAR_FLIP):
            r = subprocess.run(["bash", g, p], capture_output=True, text=True)
            if r.returncode != 0:
                msgs.append(os.path.basename(g) + ": " + next((l.strip() for l in (r.stdout + r.stderr).splitlines() if "[FAIL]" in l), "fails")[:110])
        return msgs
    finally:
        os.remove(p)


def check_v1(cap, stop, role, stop_f, invalid, grammar):
    """V1: complete, every mandatory field, no duplicates, the grammar. -> True when V1 holds"""
    ok = True
    last = max([t for t, _ in cap["status"]], default=None)
    if grammar:
        gm = run_grammar(cap)
        if gm:
            (stop_f if role == "F" and (cap["fatal"] or cap["warn"]) else invalid).append("V1 %s: the grammar check fails: %s" % (cap["path"], gm[0]))
            ok = False
    bad = [t for t, l in cap["status"] if not status_ok(l)]
    if bad:
        invalid.append("V1 %s: %d status line(s) lack a mandatory field: first t=%d - a lost byte; the boot is repeated, not repaired" % (cap["path"], len(bad), bad[0]))
        ok = False
    if cap["t_dups"]:
        invalid.append("V1 %s: %d duplicate status line(s) (t repeated)" % (cap["path"], cap["t_dups"]))
        ok = False
    if last is None or last < stop:
        what = "ends at t=%s, before its stop %ds" % (last, stop)
        sig = ("an EMPTY capture (R-C0-EL3FP trap 1)" if not cap["banners"] else
               "the capture ends at marker 3: no marker 4 (R-C0-EL3FP trap 2)" if (cap["m3"] and not cap["m4"]) else
               "a hang or an interrupted capture after marker %s" % ("5" if cap["m5"] else "4" if cap["m4"] else "3" if cap["m3"] else "-"))
        if role == "F" or not cap["banners"] or (cap["m3"] and not cap["m4"]):
            stop_f.append("V1 %s: %s %s: %s" % (cap["path"], "an F capture" if role == "F" else "a capture", what, sig))
        else:
            invalid.append("V1 %s: an S capture %s (capture damage or an interrupted run)" % (cap["path"], what))
        ok = False
    return ok


def wk_problems(cap):
    ws = [(t, window_of(l)["wk"]) for t, l in cap["status"]]
    bad = []
    byt = dict(ws)
    if any(w is None or w[1:] != (2, 1) for _, w in ws):
        bad.append("a status line without ' wk=<w1>/2/1'")
        return bad
    pairs = [(t, byt[t][0] - byt[t - 5][0]) for t, _ in ws if (t - 5) in byt and t - 5 >= WARM]
    low = [(t, d) for t, d in pairs if d < WK_STEP]
    if low:
        const = all(d == 0 for _, d in pairs)
        bad.append("wk %s: the step is below %d at t=%s (smallest %d)" % ("is CONSTANT (the worker did not run)" if const else "rises too slowly", WK_STEP, ",".join(str(t) for t, _ in low[:5]), min(d for _, d in low)))
    if not pairs:
        bad.append("no consecutive pair of status lines from t=%d: wk cannot be judged" % WARM)
    return bad


def check_v2(cap):
    """V2 for an F capture: -> list of problems"""
    bad = []
    for need in ("smp=on", "smp-cores=on"):
        if need not in cap["toks"]:
            bad.append("banner has no %s" % need)
    extra = [t for t in cap["toks"] if t in RESEARCH or t.startswith("cores-depth=")]
    if extra:
        bad.append("banner has a research token %s" % extra)
    if cap["g6"] != 1:
        bad.append("%d G6 line(s), want exactly 1" % cap["g6"])
    if cap["smp_lines"] != cap["g6"]:
        bad.append("%d [SMP] line(s) that are not the one G6" % (cap["smp_lines"] - cap["g6"]))
    if cap["cores_block"]:
        bad.append("a cores: block (image C prints none, D4)")
    if cap["warn"] or cap["fatal"]:
        bad.append("WARNING x%d / FATAL or [FAIL] x%d %s" % (cap["warn"], cap["fatal"], cap["fatal_lines"][:1]))
    nos = [t for t, l in cap["status"] if not window_of(l)["smp33"]]
    if nos:
        bad.append("status line(s) without ' smp=3/3' (first t=%d)" % nos[0])
    bad += wk_problems(cap)
    return bad


def check_v3(cap):
    """V3 for an S capture: -> (invalid problems, stop problems)"""
    inv, stp = [], []
    if "smp-cores=on" in cap["toks"]:
        inv.append("banner has smp-cores=on (a wrong image)")
    if cap["cores_block"]:
        inv.append("a cores: block")
    if "smp=on" not in cap["toks"]:
        inv.append("banner has no smp=on")
    if cap["g6"] != 1:
        stp.append("%d G6 line(s), want exactly 1" % cap["g6"])
    if cap["warn"] or cap["fatal"]:
        stp.append("WARNING x%d / FATAL or [FAIL] x%d" % (cap["warn"], cap["fatal"]))
    wks = [window_of(l)["wk"] for _, l in cap["status"]]
    if any(w != (3, 2, 1) for w in wks):
        stp.append("wk is not 3/2/1 on every status line (a wk that moves on an S boot: the cores ran)")
    return inv, stp


def v4_problems(cap):
    nz = [t for t, l in cap["status"] if (window_of(l)["throttled"] or 0) != 0]
    return nz


def banner_checks(cap, want_names, invalid):
    if cap["name"] is None:
        return
    if cap["name"] not in want_names:
        invalid.append("%s: image name %r is not one of %s (a wrong image)" % (cap["path"], cap["name"], "/".join(want_names)))
    if len(cap["banners"]) != 1:
        invalid.append("%s: %d banners (the capture must hold exactly one boot)" % (cap["path"], len(cap["banners"])))


# ---------------------------------------------------------------------------------------------------------------- the benchmark
def evaluate_benchmark(paths, out=print, grammar=True, images=None):
    caps = [load(p) for p in paths]
    stop_f, invalid = [], []
    for c in caps:
        c["role"] = None
        if c["name"] is None:
            stop_f.append("%s: no banner at all - an EMPTY capture (R-C0-EL3FP trap 1, or capture damage)" % c["path"])
            continue
        c["role"] = "S" if c["name"] == "r0543-bench-s" else ("F" if c["name"] == "r0543-bench-f" else None)
        banner_checks(c, ("r0543-bench-s", "r0543-bench-f"), invalid)
        c["title"] = title_of(c["disk"])
        if c["title"] is None:
            invalid.append("%s: disk=%r is none of State of the Art, Capricorn One, Wb13_1 (a wrong diskette)" % (c["path"], c["disk"]))
    out("=== R0543 sitting rule (benchmark): %d capture(s) ===" % len(caps))
    byt = {}
    for c in caps:
        if c.get("role") and c.get("title"):
            byt.setdefault(c["title"], {}).setdefault(c["role"], []).append(c)
    for t in TITLES:
        for r in ("S", "F"):
            n = len(byt.get(t, {}).get(r, []))
            if n != 1:
                invalid.append("title %s arm %s: %d capture(s), want exactly 1" % (TITLES[t][0], r, n))
    V = {}
    v1 = []
    for c in caps:
        if c.get("role") and c.get("title"):
            if not check_v1(c, TITLES[c["title"]][1], c["role"], stop_f, invalid, grammar):
                v1.append(c["path"])
    V["V1"] = not v1
    v2 = []
    for c in caps:
        if c.get("role") == "F":
            bad = check_v2(c)
            if bad:
                v2.append(c["path"])
                stop_f.append("V2 %s: %s - a STOP with a finding (never repeated)" % (c["path"], "; ".join(bad)))
    V["V2"] = not v2
    v3 = []
    for c in caps:
        if c.get("role") == "S":
            inv, stp = check_v3(c)
            if inv or stp:
                v3.append(c["path"])
            for m in inv:
                invalid.append("V3 %s: an S capture: %s" % (c["path"], m))
            for m in stp:
                stop_f.append("V3 %s: an S capture: %s - a STOP with a finding" % (c["path"], m))
    V["V3"] = not v3
    v4 = []
    for c in caps:
        nz = v4_problems(c)
        if nz:
            v4.append(c["path"])
            invalid.append("V4 %s: throttled non-zero at t=%s (a non-deterministic cause: the boot is repeated)" % (c["path"], ",".join(map(str, nz[:6]))))
    V["V4"] = not v4
    v6 = []
    for t, d in byt.items():
        if len(d.get("S", [])) == 1 and len(d.get("F", [])) == 1 and d["S"][0]["disk"] != d["F"][0]["disk"]:
            v6.append(t)
            invalid.append("V6 %s: the two images carry different disk= names (%r, %r)" % (TITLES[t][0], d["S"][0]["disk"], d["F"][0]["disk"]))
    V["V6"] = not v6
    # V7 and V8 (only on titles whose two captures are present)
    v7, v8 = [], []
    v8_lines = {}
    for t, d in byt.items():
        if len(d.get("S", [])) == 1 and len(d.get("F", [])) == 1:
            S, F = d["S"][0], d["F"][0]
            sl, fl_ = dict(S["status"]), dict(F["status"])
            for tt in sorted(set(sl) & set(fl_)):
                if tt > TITLES[t][1]:
                    continue
                for k in V7F:
                    if fld(sl[tt], k) != fld(fl_[tt], k):
                        v7.append((t, tt, k, fld(sl[tt], k), fld(fl_[tt], k)))
                for k in V8F:
                    a, b = num(sl[tt], k), num(fl_[tt], k)
                    if a is not None and b is not None and b > a:
                        v8.append((t, tt, k, a, b))
    V["V7"] = not v7
    V["V8"] = not v8
    for m in v7[:6]:
        stop_f.append("V7 %s t=%d: field %s differs (S %s, F %s) - the machine's published state differs between the images (Manifest 4.4): a STOP with a finding, never repeated" % (TITLES[m[0]][0], m[1], m[2], m[3], m[4]))
    for k in ("V1", "V2", "V3", "V4", "V6", "V7", "V8"):
        out("  %s %s" % (k, "holds" if V[k] else "FAILS"))
    out("  V5 (start4.elf of 2026-06-18, no armstub*.bin: Francesco states it after the sitting; not checkable here, not judged)")
    out("  V7 note: state equality is exact only between images with the same step structure (ADR-0082 D8): S and F share it; the Reference's loop does not (the Reference-against-today pair on State of the Art reads 36/37, G0 4.3). The eight fields are the author's choice (A-Q1 (v)): %s" % " ".join(V7F))
    if images:
        out("  V6 build evidence (quoted from %s):" % images)
        for l in open(images, encoding="utf-8", errors="replace").read().splitlines():
            if l.strip():
                out("      " + l.strip()[:180])
    for m in stop_f:
        out("  [STOP] " + m)
    for m in invalid:
        out("  [INVALID] " + m)
    if stop_f:
        out("VERDICT: STOP WITH A FINDING. Never repeated: the machine is deterministic and a repeat would hide the evidence. -DAMINDS_SMP_CORES=OFF is the fallback (the default stays OFF "
            "on main); gate-deep-investigation (Fable) for the finding only. A FATAL cores-stall on a legal program also fires R-Q3-RETURN. Nothing below is read as a result.")
        return 20
    if invalid:
        out("VERDICT: INVALID BOOT: repeat the boot(s) concerned; nothing is read as a result.")
        return 21
    if v8:
        by = {}
        for t, tt, k, a, b in v8:
            by.setdefault((t, k), []).append("t=%d S %d F %d" % (tt, a, b))
        for (t, k), w in sorted(by.items()):
            out("  [V8] %s: %s is higher in F than in S in %d window(s): %s" % (TITLES[t][0], k, len(w), "; ".join(w[:6])))
        if any(k == "tx_stalls" for _, k in by):
            out("  V8: tx_stalls differs; the line length of F may be the cause (F's status lines are longer: wk=77318/2/1 against 3/2/1); the outcome is tier 2 at best")
        out("  V8 violated: the outcome can not be tier 1; it is tier 2 at best, with the windows listed above (S1 = a)")
    # C5: max_step_cck of every capture
    for c in sorted(caps, key=lambda x: (x["title"], x["role"])):
        ms = max([window_of(l)["mscck"] or 0 for _, l in c["status"]], default=0)
        out("  max_step_cck %-16s %s: %d cck = %s lines%s" % (TITLES[c["title"]][0], c["role"], ms, fl(Fraction(ms, 227), 1),
                                                                 "   R-FQ-BOARD trigger 1 fired (>= %d cck = 255 lines): a trigger of a register row, not a tier" % TRIG_CCK if (c["role"] == "F" and ms >= TRIG_CCK) else ""))
    titles = {}
    for t in TITLES:
        S = windows_of(byt[t]["S"][0], TITLES[t][1])
        F = windows_of(byt[t]["F"][0], TITLES[t][1])
        titles[t] = (S, F, judge_title(S, F), byt[t]["S"][0], byt[t]["F"][0])
    worst = 0
    und = []
    for t, (S, F, j, cs, cf) in titles.items():
        out("")
        out("--- %s (stop t=%ds): valid windows S=%d F=%d, common %d, n(H)=%d, runs %s" % (TITLES[t][0], TITLES[t][1], len(S), len(F), len(j["common"]), j["n"],
                                                                                         [(r[0], r[-1], len(r)) for r in runs_of(j["H"])]))
        if j["undetermined"]:
            und.append(t)
            out("    n(H) = %d < 5: UNDETERMINED - not repeated (H is fixed by S alone and the machine is deterministic); the numbers go to Francesco" % j["n"])
        for label, ts, s, tier, adv, cov in j["units"]:
            out("    %-18s n=%-3d nHc=%-3d dR=%s eff=%s min(ratio_F)=%s dC=%s%% dI=%s%% dL=%s%% dcyc=%s dm=%s tau=%s -> tier %d%s" % (
                label, s["n"], s["nHc"], fl(s["dR"], 2), fl(s["eff"], 1), s["minF"], fl(s["dC"]), fl(s["dI"]), fl(s["dL"]), fl(s["dcyc"], 2), fl(s["dm"], 4), fl(s["tau"], 2), tier,
                ("" if tier == 1 else " (adverse %s, covered %s, eff<99 %s)" % ("yes" if adv else "no", "yes" if cov else "no", "yes" if s["eff"] < EFF_MIN else "no"))))
        if j["units"]:
            wu = max(j["units"], key=lambda u: u[3])
            out("    title tier %d; the worst unit: %s, windows t=%s" % (j["tier"], wu[0], ",".join(map(str, wu[1]))))
            worst = max(worst, j["tier"])
        out("    window table (t: ratio S/F, cpf S/F, bpf S/F, ipf S/F, lpf S/F, temp_mC S/F; * = in H):")
        for t_ in j["common"]:
            a, b = S[t_], F[t_]
            out("      t=%-4d %s ratio %3d/%3d cpf %s/%s bpf %s/%s ipf %s/%s lpf %s/%s temp %s/%s" % (
                t_, "*" if t_ in j["H"] else " ", a["ratio"], b["ratio"], fl(cpf(a, "cyc"), 1), fl(cpf(b, "cyc"), 1), fl(cpf(a, "brmis"), 3), fl(cpf(b, "brmis"), 3),
                fl(cpf(a, "inst"), 1), fl(cpf(b, "inst"), 1), fl(cpf(a, "l1d"), 2), fl(cpf(b, "l1d"), 2), a["temp"], b["temp"]))
        if j["common"]:
            allw = stats(S, F, j["common"])
            out("    F minus S over ALL common windows (recorded, not judged): n=%d dR=%s dC=%s%% dI=%s%% dL=%s%%" % (allw["n"], fl(allw["dR"], 2), fl(allw["dC"]), fl(allw["dI"]), fl(allw["dL"])))
            lp = lambda W, ts: fl(median([cpf(W[x], "l1d") for x in ts]), 3)
            out("    l1d per field (R-FLIP-L1D: read and recorded, not judged): median over H, S %s F %s; median over all common windows, S %s F %s" % (
                lp(S, j["H"]) if j["H"] else "n/a", lp(F, j["H"]) if j["H"] else "n/a", lp(S, j["common"]), lp(F, j["common"])))
            hi = [x for x in j["common"] if x not in j["H"]]
            low = [x for x in hi if S[x]["ratio"] >= 99 and F[x]["ratio"] < 99]
            out("    windows outside H (ratio_S >= 100; F not judged there): %d%s; reading, the floor 'F >= 99 where S >= 99': %s" % (
                len(hi), (" [t: ratio S/F " + ", ".join("%d: %d/%d" % (x, S[x]["ratio"], F[x]["ratio"]) for x in hi[:12]) + (" ..." if len(hi) > 12 else "") + "]") if hi else "",
                "held" if not low else "BELOW the floor at t=%s (recorded, not judged)" % ",".join(map(str, low))))
    out("")
    if und:
        out("PICTURE/SOUND: Francesco's statement outstanding - a tier 1 verdict is 'tier 1, pending his statement' (ADR-0082 D3)")
        out("VERDICT: UNDETERMINED (n(H) < 5 for %s). Not repeated; the numbers go to Francesco." % ", ".join(TITLES[t][0] for t in und))
        return 12
    if v8 and worst == 1:
        worst = 2
        out("V8: the outcome is capped at tier 2 (S1 = a)")
    out("OUTCOME = the worst tier of the three titles = tier %d" % worst)
    out("PICTURE/SOUND: Francesco's statement outstanding - a tier 1 verdict is 'tier 1, pending his statement' (ADR-0082 D3)")
    if worst == 1:
        out("VERDICT: TIER 1, pending his statement - the shipped image with the cores on is not worse than today's image on the three titles, for H and for every block, with the effect present "
            "(median ratio_F >= 99). R-CORES-DEFAULT closes at the freeze, and r0543-gate3 merges, once he has said that picture and sound were as usual (ADR-0082 D3).")
        return 0
    if worst == 2:
        out("VERDICT: TIER 2 - R0543's reading, not the decision: the numbers, the attribution and the layout-lottery reading go to Francesco; the session never accepts it. If he accepts, "
            "R0543 freezes with his words recorded and merges; if he refuses, the default stays OFF on main and the branch is evidence.")
        return 10
    out("VERDICT: TIER 3 - STOP. The default stays OFF on main; the previous image stays on the card; gate-deep-investigation (Fable) for the finding only; R0543 does not freeze.")
    return 11


# ---------------------------------------------------------------------------------------------------------------- the write test and the optional boots
WALK_OK = re.compile(r"dirs=33 errors=0 unref=0 bmx=0")


def f_common(cap, stop, stop_f, invalid, grammar, out, label):
    """V1, V2, V4 of an F capture of the write test or an optional boot -> True when no stop/invalid was added"""
    n0 = len(stop_f) + len(invalid)
    banner_checks(cap, ("r0543-bench-f",), invalid)
    if cap["name"] is None:
        stop_f.append("%s: %s: an EMPTY capture" % (label, cap["path"]))
        return False
    if "smp=on" not in cap["toks"] or "smp-cores=on" not in cap["toks"]:
        invalid.append("%s: the banner is not an F banner (smp=on smp-cores=on): %s" % (label, cap["path"]))
    check_v1(cap, stop, "F", stop_f, invalid, grammar)
    bad = check_v2(cap)
    if bad:
        stop_f.append("%s V2 %s: %s" % (label, cap["path"], "; ".join(bad)))
    nz = v4_problems(cap)
    if nz:
        invalid.append("%s V4 %s: throttled non-zero at t=%s" % (label, cap["path"], ",".join(map(str, nz[:6]))))
    return len(stop_f) + len(invalid) == n0


def evaluate_w(args, out=print, grammar=True):
    if len(args) < 4:
        return 2
    c7, c8 = load(args[0]), load(args[1])
    w1, w2 = open(args[2], encoding="utf-8", errors="replace").read(), open(args[3], encoding="utf-8", errors="replace").read()
    stop_f, invalid, fails = [], [], []
    out("=== R0543 sitting rule (write test, R0531's method): boots 7 and 8 ===")
    for c, stop, lab in ((c7, 255, "boot 7"), (c8, 60, "boot 8")):
        f_common(c, stop, stop_f, invalid, grammar, out, lab)
        if c["name"] is not None and (c["disk"] or "") != "wbtest.adf":
            invalid.append("%s: disk=%r, want wbtest.adf (a wrong diskette)" % (lab, c["disk"]))
    if c7["status"]:
        t, l = c7["status"][-1]
        for k, want in (("gen", 26), ("wt_commits", 26), ("wt_sectors", 26), ("wt_failures", 0), ("wt_long_stops", 0)):
            if num(l, k) != want:
                fails.append("boot 7: %s=%s on the last status line (t=%d), want %d (R0531's reading)" % (k, fld(l, k), t, want))
    else:
        fails.append("boot 7 has no status line")
    for t, l in c8["status"]:
        if num(l, "gen") != 0 or num(l, "wt_commits") != 0:
            fails.append("boot 8: gen=%s wt_commits=%s at t=%d, want 0 and 0 on every line" % (fld(l, "gen"), fld(l, "wt_commits"), t))
            break
    for lab, w in (("WALK1 (the card file after boot 7)", w1), ("WALK2 (after boot 8)", w2)):
        if not WALK_OK.search(w):
            fails.append("%s is %r, want dirs=33 errors=0 unref=0 bmx=0" % (lab, w.strip()[:90]))
    sha = [open(p, encoding="utf-8", errors="replace").read().strip() for p in args[4:6]]
    for i, s in enumerate(sha, 1):
        out("  card file %d sha (recorded, not judged): %s%s" % (i, s[:80], "  == R0531's first-boot file" if i == 1 and WT_FIRST in s else ("  differs from R0531's first-boot file: a finding to read, not a failure" if i == 1 else "")))
    for m in stop_f:
        out("  [STOP] " + m)
    for m in invalid:
        out("  [INVALID] " + m)
    for m in fails:
        out("  [FAIL] " + m)
    out("  Francesco's report that Workbench reached the desktop in boot 8: his words, recorded by the session, not a thing a capture shows")
    if stop_f or fails:
        out("WRITE TEST: FAIL - a STOP with a finding (never repeated)")
        return 1
    if invalid:
        out("WRITE TEST: INVALID - repeat the boot(s) concerned")
        return 21
    out("WRITE TEST: PASS (boot 7: gen=26 wt_commits=26 wt_sectors=26 wt_failures=0 wt_long_stops=0, walker dirs=33 errors=0 unref=0 bmx=0; boot 8: gen=0 wt_commits=0 on every line, walker the same)")
    return 0


def evaluate_o(paths, out=print, grammar=True):
    stop_f, invalid = [], []
    out("=== R0543 sitting rule (optional boots) ===")
    for i, p in enumerate(paths, 9):
        c = load(p)
        f_common(c, 60, stop_f, invalid, grammar, out, "optional boot %d" % i)
        if c["name"] is not None:
            ms = max([window_of(l)["mscck"] or 0 for _, l in c["status"]], default=0)
            wks = [window_of(l)["wk"] for _, l in c["status"]]
            out("  %s: disk=%s, max_step_cck %d cck = %s lines%s, wk last %s (printed, not judged)" % (
                p, c["disk"], ms, fl(Fraction(ms, 227), 1), "   R-FQ-BOARD trigger 1 fired (>= %d cck)" % TRIG_CCK if ms >= TRIG_CCK else "", wks[-1] if wks else None))
    for m in stop_f + invalid:
        out("  [NOT OK] " + m)
    out("OPTIONAL BOOTS: %s (never part of the tier)" % ("OK" if not (stop_f or invalid) else "NOT OK"))
    return 0 if not (stop_f or invalid) else 1


# ---------------------------------------------------------------------------------------------------------------- the selftest
def W(ratio=95, cyc=1000000, inst=1500000, brmis=10000, l1d=20000, fields=250, thr=0, temp=40000):
    return {"ratio": ratio, "cyc": cyc, "inst": inst, "brmis": brmis, "brpred": 100, "l1d": l1d, "fields": fields, "throttled": thr, "temp": temp}


def series(ts, **kw):
    return {t: W(**kw) for t in ts}


def scaled(S, ts, p, scale_ratio=True):
    F = {t: dict(w) for t, w in S.items()}
    for t in ts:
        w = F[t]
        w["cyc"] = Fraction(w["cyc"]) * (1 + p)
        if scale_ratio:
            w["ratio"] = Fraction(w["ratio"]) / (1 + p)
    return F


def pc_header(port="/dev/ttyUSB0"):
    return "\n".join(_r42.PC_HDR[:2] + ["port is        : " + port] + _r42.PC_HDR[3:]) + "\n"


def capture_text(role, disk, windows, stop, g6=1, extra_smp=0, smp33=True, thr=None, research=None, name=None, damage=None, truncate_at=None, wk="rise", cores_block=False,
                 cores_tok=True, smp_tok=True, last_t=None, v7=None, counters=None, warn=False, fatal=False, picocom=False, cut_tail=False, wk_step=12000, mscck=None, run_end=False, depth_tok=False):
    nm = name or ("r0543-bench-f" if role == "F" else "r0543-bench-s")
    cfg = "layout=default kickstart=yes music=on stages=off"
    if smp_tok:
        cfg += " smp=on"
    if role == "F" and cores_tok:
        cfg += " smp-cores=on"
    if research:
        cfg += " " + research
    if depth_tok:
        cfg += " cores-depth=32"
    cfg += " disk=" + disk
    L = []
    if picocom:
        L += pc_header().rstrip("\n").split("\n") + [""]
    L += ["=== Aminds IMAGE: %s [%s] ===" % (nm, cfg), "=== Aminds R0374 - Target Configuration ===",
          "[BOOT] 1-2 entry reached, .bss cleared; firmware entry EL=2, running at EL1", "[BOOT] 3 building translation tables, enabling MMU + D-cache + I-cache"]
    if truncate_at == 3:
        return "\n".join(L) + "\n"
    L.append("[BOOT] 4 MMU and caches ENABLED - this line came through the new mapping")
    for _ in range(g6):
        L.append("[SMP] cores 1-3 arrived 3/3 hyp=ABC fp=ok join=ok stk=ok core0-fp=ok arr_us=5/5/5")
    for _ in range(extra_smp):
        L.append("[SMP] refused: already-released")
    L += ["[BOOT] 5 C environment live, machine model linked", "[BOOT] 6 am_machine_init -> AM_OK"]
    for t in range(5, (last_t or stop) + 1, 5):
        w = windows.get(t)
        if role == "F":
            if wk == "const":
                wkt = "wk=77318/2/1"
            elif wk == "missing":
                wkt = ""
            elif isinstance(wk, int):
                wkt = "wk=%d/2/1" % (wk * (t // 5))
            else:
                wkt = "wk=%d/2/1" % (wk_step * (t // 5))
        else:
            wkt = "wk=%d/2/1" % (3 + 100 * (t // 5)) if wk == "moves" else "wk=3/2/1"
        smp = (" smp=3/3 " if smp33 else " smp=2/3 ") + wkt
        vals = {"frame": str(t * 50), "pc": "$%08X" % (0xFC0726 + 2 * t), "dmacon": "$07FF", "bplcon0": "$6200", "color00": "$0502", "dsk": "m1c44s0d0a0l$4000", "chng": "0", "gen": "0"}
        vals.update((v7 or {}).get(t, {}))
        cn = {"dsk_overflows": "0", "dsk_underruns": "0", "fifo_empty_drains": "0", "tx_stalls": "0", "uart_rx_overruns": "0", "wt_failures": "0", "wt_commits": "0", "wt_sectors": "0", "wt_long_stops": "0"}
        cn.update({k: str(v) for k, v in (counters or {}).get(t, {}).items()})
        ms = (mscck or {}).get(t, 19391)
        if w is None:
            pm, ratio, fields, thx, temp = " pmu=void w=1/0/1/0/1/0", 100, 250, 0, 40000
        else:
            pm = " pmu: inst=%d cyc=%d brmis=%d brpred=%d l1d=%d ipc_x100=159 w=16/0/6/0/3/0" % (round(w["inst"]), round(w["cyc"]), w["brmis"], w["brpred"], round(w["l1d"]))
            ratio, fields, thx, temp = round(w["ratio"]), w["fields"], w["throttled"], w["temp"]
        if thr is not None and t == 60:
            thx = thr
        line = ("[R0449 KS] t=%ds frame=%s pc=%s dmacon=%s bplcon0=%s color00=%s ratio=%d max_step_cck=%d dsk_overflows=%s dsk_underruns=%s dsk=%s chng=%s gen=%s%s%s fifo_empty_drains=%s "
                "max_drain_gap_us=134 vs: off aw: fields=%d fill_min=196 rs_step=64225..66847 lead_min_us=-6198046 late=250 kbd_present=false kbd_bad_sync=0 kbd_bad_frame=0 kbd_seq_gaps=0 "
                "uart_rx_overruns=%s in_refused=0 kbd_packets=0 wt_commits=%s wt_sectors=%s wt_failures=%s wt_max_stop_us=0 wt_first_stop_us=0 wt_last_stop_us=0 wt_long_stops=%s tx_stalls=%s "
                "tx_max_fill=2464 pres_inline=0 pres_peak=199/706 throttled=0x%08x temp_mC=%d") % (
                    t, vals["frame"], vals["pc"], vals["dmacon"], vals["bplcon0"], vals["color00"], ratio, ms, cn["dsk_overflows"], cn["dsk_underruns"], vals["dsk"], vals["chng"], vals["gen"],
                    pm, smp, cn["fifo_empty_drains"], fields, cn["uart_rx_overruns"], cn["wt_commits"], cn["wt_sectors"], cn["wt_failures"], cn["wt_long_stops"], cn["tx_stalls"], thx, temp)
        if cores_block and t == 60:
            line += " cores: kind=h fqw=0 ww=0 wws=0 mw=0 fqt=0 wwt=0 mwt=0 pend=0 stkhw=0"
        L.append(line)
        if t == 60 and run_end:
            L += ["[R0454 KS] D8 [prime, run end]: path=dma dma_hold_episodes=1660 dma_late_links=6676 min_fresh_segments=0 max_producer_gap_us=19351",
                  "        fifo_empty_seen=0 fifo_full_seen=0 ring_short=1199605 rs_step_min=64225 rs_step_max=66847 rs_step_min5=64225 rs_step_max5=66847",
                  "[R0454 KS] audio delivery: DMA (mask=0x000037F5 ch=7 DMA-Lite DEBUG.LITE=1) self-test pacing=PASS refetch=PASS fallback=none quiesce_timeouts=0", ""]
    if warn:
        L.append("[R0449 KS] WARNING something")
    if fatal:
        L.append("FATAL cores-stall wait=fq awaited=1 replayed=0 pub=0 bus=0 paula=0 pending=0 elapsed=1 site=step")
    txt = "\n".join(L) + "\n"
    if damage == "g6":
        txt = txt.replace("core0-fp=ok", "core0-fp=0k", 1)
    elif damage == "field":
        txt = txt.replace("throttled=", "thr0ttled=", 1)
    elif damage == "wk":
        txt = txt.replace(" wk=", " wx=", 1)
    if picocom:
        txt += "\r\nTerminating...\r\nSkipping tty reset...\r\nThanks for using picocom\r\n"
    if cut_tail:
        txt += "[R0449 KS] t=999s frame=1 pc=$000"
    return txt


def second_reader(args, env=None):
    """the second reader (Perl, Math::BigRat): -> (exit code, output) or None when it is not available"""
    if not os.path.exists(SECOND):
        return None
    e = dict(os.environ)
    e.update(env or {})
    r = subprocess.run(["bash", SECOND] + args, capture_output=True, text=True, env=e)
    return r.returncode, r.stdout + r.stderr


def outcome_line(lines):
    for l in lines:
        if l.startswith("OUTCOME ="):
            return l.split("=")[-1].strip()
    return None


def selftest():
    fails, n = [], [0]
    nsecond = [0]

    def case(name, cond, detail=""):
        n[0] += 1
        if not cond:
            fails.append(name + (": " + detail if detail else ""))
            print("  [FAIL] " + name + (": " + detail if detail else ""))
            if os.environ.get("DFR_FAILFAST"):          # the mutation runner: the first failed case is the kill
                print("%d case(s), %d failed (stopped at the first: DFR_FAILFAST)" % (n[0], len(fails)))
                sys.exit(1)
        else:
            print("  [PASS] " + name)

    SOTA, CAP, WB = "State of the Art (Spaceballs).adf", "Capricorn One (Cydonia).adf", "Wb13_1.adf"
    ts_sota = list(range(30, 185, 5))
    caprH = [30, 35, 40, 105, 110, 115, 120] + list(range(180, 210, 5))
    ts_wb = list(range(30, 205, 5))
    base = {"sota": series(range(5, 185, 5)), "capricorn": series(range(5, 210, 5)), "wb13": series(range(5, 205, 5))}
    # the default sitting: S ratios 76-93 (H), F paced at 100 (ratio_F = 100): tier 1 by construction
    def ws(ts, rs=90):
        return {t: W(ratio=rs) for t in ts}

    def sitting(F_over=None, S_over=None, per=None, grammar=False, second=True):
        """-> (exit code, lines, second reader's (exit, outcome) or None). F_over / S_over: {title: windows}; per: {(title, role): capture kwargs}"""
        tmp = tempfile.mkdtemp(prefix="r0543_st.")
        paths = []
        spec = [("sota", "S", SOTA, 180), ("sota", "F", SOTA, 180), ("capricorn", "F", CAP, 205), ("capricorn", "S", CAP, 205), ("wb13", "S", WB, 200), ("wb13", "F", WB, 200)]
        for i, (tk, role, disk, stop) in enumerate(spec):
            Sw = (S_over or {}).get(tk, {t: W(ratio=90) for t in range(5, stop + 1, 5)})
            Fw = (F_over or {}).get(tk, {t: W(ratio=100) for t in range(5, stop + 1, 5)})
            kw = dict((per or {}).get((tk, role), {}))
            dsk = kw.pop("disk", disk)
            p = os.path.join(tmp, "c%d.log" % i)
            open(p, "w").write(capture_text(role, dsk, Sw if role == "S" else Fw, stop, **kw))
            paths.append(p)
        out = []
        rc = evaluate_benchmark(paths, out=out.append, grammar=grammar)
        sec = None
        if second and os.path.exists(SECOND):
            r = second_reader(["benchmark"] + paths, {"DFR_NO_GRAMMAR": "" if grammar else "1"})
            nsecond[0] += 1
            sec = (r[0], outcome_line(r[1].splitlines())) if r else None
        for p in paths:
            os.remove(p)
        os.rmdir(tmp)
        return rc, out, sec

    def agree(sec, rc, out):
        """the second reader gives the same exit code and the same outcome tier"""
        return sec is None or (sec[0] == rc and sec[1] == outcome_line(out))

    def sit(name, want_rc, **kw):
        rc, out, sec = sitting(**kw)
        case(name, rc == want_rc and agree(sec, rc, out) and sec is not None, "rc %d (want %d); second reader %s" % (rc, want_rc, sec))
        return rc, out

    # --- the tiers
    rc, out = sit("identical arms with F paced (ratio_F = 100, ratio_S 90): tier 1, exit 0", 0)
    pic = [i for i, l in enumerate(out) if l.startswith("PICTURE/SOUND")]
    case("... the PICTURE/SOUND line comes immediately before the VERDICT line", len(pic) == 1 and out[pic[0] + 1].startswith("VERDICT") and "pending his statement" in out[pic[0] + 1])
    # one-sided: a favourable difference is tier 1
    Sd = {"sota": ws(range(5, 185, 5), 80)}
    Fd = {"sota": scaled(Sd["sota"], ts_sota, Fraction("-0.30"), scale_ratio=False)}
    for t in Fd["sota"]:
        Fd["sota"][t]["ratio"] = 99
    sit("a favourable difference is tier 1 (the one-sided change): F unpaced at 99, cycles -30 %", 0, S_over=Sd, F_over=Fd)
    # dR boundary: F unpaced, cycles +1 % (tier 1 by dC), the ratio shifted
    def dr(diff, title="sota"):
        Sx = ws(range(5, 185, 5), 90)
        Fx = scaled(Sx, ts_sota, Fraction("0.01"), scale_ratio=False)
        for w in Fx.values():
            w["ratio"] = Fraction(w["ratio"]) + Fraction(diff)
        return Sx, Fx
    Sx, Fx = dr("-1")
    sit("dR exactly -1.0 (F unpaced, eff 89..): not adverse; but eff < 99 so tier 2 (the effect is absent)", 10, S_over={"sota": Sx}, F_over={"sota": Fx})
    # eff test needs F near 100: use S 100- style: S 95, F 94 = dR -1 with eff 94 -> tier 2 by eff; build the adverse/boundary cases with eff >= 99 by using S = 100 - not allowed in H.
    # So the boundary cases use S ratio 99 (in H), F ratio 99/100: dR = 0 / -1 / +1 ... eff = 98..99
    def ratio_case(rs, rf, dcyc_p=Fraction("0.01")):
        Sx = ws(range(5, 185, 5), rs)
        Fx = scaled(Sx, ts_sota, dcyc_p, scale_ratio=False)
        for w in Fx.values():
            w["ratio"] = rf
        return {"sota": Sx}, {"sota": Fx}
    Sx, Fx = ratio_case(99, 99)
    sit("eff exactly 99 (S 99, F 99, cycles +1 %): tier 1", 0, S_over=Sx, F_over=Fx)
    Sx, Fx = ratio_case(98, 98)
    rc, out = sit("eff 98 (S 98, F 98): tier 2 (the effect short)", 10, S_over=Sx, F_over=Fx)
    # an even count: median of 98 and 100 = 99 -> tier 1 ; 98 and 99 = 98.5 -> tier 2
    Sx = {"sota": ws(range(5, 185, 5), 90)}
    Fx = {"sota": {t: W(ratio=(98 if (t // 5) % 2 else 99)) for t in range(5, 185, 5)}}
    # H has 31 windows (odd): force an even number: windows 30..175 (30 windows) with the last one removed from S's H by making ratio_S 100
    Sev = ws(range(5, 185, 5), 90)
    Sev[180] = W(ratio=100)
    Fev = {t: W(ratio=(98 if (t // 5) % 2 == 0 else 99)) for t in range(5, 185, 5)}
    sit("eff 98.5 over an even count (15 windows at 98, 15 at 99): tier 2", 10, S_over={"sota": Sev}, F_over={"sota": Fev})
    Fev2 = {t: W(ratio=(99 if (t // 5) % 2 == 0 else 100)) for t in range(5, 185, 5)}
    sit("eff 99.5 over an even count (99 / 100): tier 1", 0, S_over={"sota": Sev}, F_over={"sota": Fev2})
    # dR boundary with eff >= 99: S at 99.. F at 100 cannot have dR < -1 in H alone; use S ratio 100? Not in H. So dR < -1 needs eff < 99 whenever S < 100: S=99, F=97.9 -> eff 97.9: tier 2/3
    S99 = ws(range(5, 185, 5), 99)
    def dr_case(rf, dp):
        Fx = scaled(S99, ts_sota, Fraction(dp), scale_ratio=False)
        for w in Fx.values():
            w["ratio"] = Fraction(rf)
        return Fx
    sit("dR exactly -1.0 with +1 % cycles: not adverse (dR < -1 is false), eff 98 -> tier 2 (the effect short)", 10, S_over={"sota": S99}, F_over={"sota": dr_case(98, "0.01")})
    sit("dR -2 with cycles +1 % (dcyc 40 > tau 20): adverse and not covered -> tier 3", 11, S_over={"sota": S99}, F_over={"sota": dr_case(97, "0.01")})
    sit("dR -2 with cycles equal (dcyc 0 in the band at dm = 0): adverse and covered -> tier 2", 10, S_over={"sota": S99}, F_over={"sota": dr_case(97, "0")})
    # dC boundary (exact fractions): F unpaced 99, S 99, cycles +2.0 % -> not adverse -> tier 1 ; +2.01 % -> adverse (dcyc 80.4 not covered) tier 3
    sit("dC exactly +2.0 % (S 99, F 99): tier 1", 0, S_over={"sota": S99}, F_over={"sota": dr_case(99, "0.02")})
    sit("dC +2.01 % (S 99, F 99): adverse, not covered: tier 3", 11, S_over={"sota": S99}, F_over={"sota": dr_case(99, "0.0201")})
    sit("dC +3 % with the cycle rise inside the mispredict band (brmis +8 per field): covered -> tier 2", 10, S_over={"sota": S99},
        F_over={"sota": {t: dict(w, brmis=w["brmis"] + 8 * 250) for t, w in dr_case(99, "0.03").items()}})
    sit("... the same with ipf +1 %: not covered -> tier 3", 11, S_over={"sota": S99},
        F_over={"sota": {t: dict(w, brmis=w["brmis"] + 8 * 250, inst=Fraction(w["inst"]) * Fraction("1.01")) for t, w in dr_case(99, "0.03").items()}})
    # tau: dR -2 with cycles +0.4 % at dm = 0 is covered only through the tau term (dcyc 16 <= tau 20): tier 2; without tau it would be tier 3
    sit("tau: dR -2 with cycles +0.4 % at dm = 0 is covered through tau (dcyc 16 <= 20): tier 2", 10, S_over={"sota": S99}, F_over={"sota": dr_case(97, "0.004")})
    # a unit where F is paced everywhere has no dC and cannot be adverse by it (cycles +50 %, ratio_F = 100)
    Fp = scaled(ws(range(5, 185, 5), 90), ts_sota, Fraction("0.5"), scale_ratio=False)
    for w in Fp.values():
        w["ratio"] = 100
    sit("a unit where F is paced everywhere has no dC and cannot be adverse by it (cycles +50 %, ratio_F = 100): tier 1", 0, S_over={"sota": ws(range(5, 185, 5), 90)}, F_over={"sota": Fp})
    # the block cases
    Sc = {t: W(ratio=90) for t in range(5, 210, 5)}
    heavy = [t for t in caprH if t >= 180]
    Fc = scaled(Sc, heavy, Fraction("0.08"), scale_ratio=False)
    for t, w in Fc.items():
        w["ratio"] = 99
    sit("a +8 % cycle cost confined to the heaviest 6 windows of a Capricorn-shaped H (3 + 4 + 6), F unpaced there: tier 3", 11,
        S_over={"capricorn": {t: (W(ratio=90) if t in caprH or t < 30 else W(ratio=100)) for t in range(5, 210, 5)}},
        F_over={"capricorn": {t: (dict(Fc[t]) if t in heavy else W(ratio=99)) for t in range(5, 210, 5)}})
    S31 = ws(range(5, 185, 5), 90)
    S31 = {t: dict(w) for t, w in S31.items()}
    F10 = {t: dict(w, ratio=99) for t, w in S31.items()}
    for t in range(100, 150, 5):
        F10[t]["cyc"] = Fraction(F10[t]["cyc"]) * Fraction("1.08")
    sit("a +8 % cost confined to 10 consecutive windows of a 31-window run: tier 3", 11, S_over={"sota": S31}, F_over={"sota": F10})
    F2 = {t: dict(w, ratio=99) for t, w in S31.items()}
    for t in (70, 75):
        F2[t]["cyc"] = Fraction(F2[t]["cyc"]) * Fraction("1.08")
    sit("... in 2 windows it is not seen (the stated limit): tier 1", 0, S_over={"sota": S31}, F_over={"sota": F2})
    Fe = {t: dict(w, ratio=100) for t, w in S31.items()}
    for t in range(100, 120, 5):
        Fe[t]["ratio"] = 98
    sit("an effect short in one block only (median ratio_F 98 in 4 windows, 100 elsewhere) is tier 2 while H as a whole reads 100", 10, S_over={"sota": S31}, F_over={"sota": Fe})
    # H defined with <100; a cost where S runs at 100 is not judged
    S100 = {t: W(ratio=100 if 100 <= t <= 130 else 90) for t in range(5, 185, 5)}
    F100 = {t: dict(w, ratio=100) for t, w in S100.items()}
    for t in range(100, 135, 5):
        F100[t]["cyc"] = Fraction(F100[t]["cyc"]) * Fraction("1.5")
    sit("windows with ratio_S = 100 are outside H: a +50 % cost there is tier 1", 0, S_over={"sota": S100}, F_over={"sota": F100})
    # alignment by t: a window missing from F leaves the others aligned (a ramp in S makes a shift show)
    Sr = {t: W(ratio=90, cyc=1000000 + 50000 * ((t - 30) // 5) if t >= 30 else 1000000) for t in range(5, 185, 5)}
    Fr_ = {t: dict(w, ratio=100) for t, w in Sr.items()}
    Fm = {t: w for t, w in Fr_.items() if t != 100}
    sit("alignment is by t: identical arms (a ramp in cycles) with one window missing from F stay tier 1", 0, S_over={"sota": Sr}, F_over={"sota": Fm})
    # n(H)
    S4 = {t: (W(ratio=90) if t < 50 else W(ratio=100)) for t in range(5, 185, 5)}
    sit("n(H) = 4 is undetermined (exit 12)", 12, S_over={"sota": S4}, F_over={"sota": {t: W(ratio=100) for t in range(5, 185, 5)}})
    S5 = {t: (W(ratio=90) if t < 55 else W(ratio=100)) for t in range(5, 185, 5)}
    sit("n(H) = 5 is determined", 0, S_over={"sota": S5}, F_over={"sota": {t: W(ratio=100) for t in range(5, 185, 5)}})
    # the 30 s warm-up
    Fw = {t: (W(ratio=60, cyc=1500000) if t < 30 else W(ratio=100)) for t in range(5, 185, 5)}
    sit("the 30 s warm-up is skipped: a heavy F in t = 5..25 only is tier 1", 0, F_over={"sota": Fw})
    # a window with throttled non-zero: invalid boot (V4) and excluded
    sit("throttled non-zero fails V4 (invalid boot, exit 21)", 21, per={("sota", "S"): {"thr": 1}})
    # --- V1
    sit("an S capture whose last status line (t=120) is before its stop is capture damage: invalid (21)", 21, per={("sota", "S"): {"last_t": 120}})
    # --- V2
    sit("an F capture with two G6 lines fails V2 (STOP, exit 20)", 20, per={("sota", "F"): {"g6": 2}})
    sit("an F capture without a G6 line fails V2 (STOP)", 20, per={("sota", "F"): {"g6": 0}})
    sit("an F capture with ' smp=2/3' fails V2 (STOP)", 20, per={("sota", "F"): {"smp33": False}})
    sit("an F capture with a research token fails V2 (STOP)", 20, per={("capricorn", "F"): {"research": "smp-bar=on"}})
    sit("an F capture with a cores: block fails V2 (STOP)", 20, per={("sota", "F"): {"cores_block": True}})
    sit("an F capture with wk constant fails V2 (the worker did not run: STOP)", 20, per={("sota", "F"): {"wk": "const"}})
    sit("an F capture with wk rising by 999 a window fails V2 (STOP)", 20, per={("sota", "F"): {"wk_step": 999, "wk": 999}})
    sit("an F capture with wk rising by exactly 1,000 a window passes V2", 0, per={("sota", "F"): {"wk": 1000}})
    sit("an F capture with a WARNING line fails V2 (STOP)", 20, per={("sota", "F"): {"warn": True}})
    sit("an F capture with a FATAL line fails (STOP)", 20, per={("capricorn", "F"): {"fatal": True}})
    sit("an F capture without smp-cores=on in the banner fails V2 (STOP)", 20, per={("sota", "F"): {"cores_tok": False}})
    # --- V3
    sit("an S capture with smp-cores=on in the banner fails V3 (a wrong image: invalid, 21)", 21, per={("sota", "S"): {"research": "smp-cores=on"}})
    sit("an S capture with a cores: block fails V3 (invalid, 21)", 21, per={("capricorn", "S"): {"cores_block": True}})
    sit("an S capture whose wk moves (the cores ran on the S image) is a STOP (20)", 20, per={("wb13", "S"): {"wk": "moves"}})
    sit("an S capture with two G6 lines is a STOP (20)", 20, per={("sota", "S"): {"g6": 2}})
    # --- V1
    sit("an F capture whose G6 line has a lost byte fails V1", 20, per={("sota", "F"): {"damage": "g6"}}, grammar=True)
    sit("an S capture with a lost byte in a status line is an invalid boot (21)", 21, per={("sota", "S"): {"damage": "field"}})
    sit("an F capture that ends at marker 3 is R-C0-EL3FP trap 2: STOP (20)", 20, per={("sota", "F"): {"truncate_at": 3}})
    sit("an F capture that ends at t=120 before its stop is a hang or an interrupted capture: STOP (20)", 20, per={("sota", "F"): {"last_t": 120}})
    sit("a wrong image name is an invalid boot (21)", 21, per={("capricorn", "S"): {"name": "r0543-bench-x"}})
    sit("a wrong diskette is an invalid boot (21)", 21, per={("capricorn", "S"): {"disk": "Other Game.adf"}})
    # --- V7
    sit("V7: one pc differing at one t is a STOP (20)", 20, per={("sota", "F"): {"v7": {95: {"pc": "$00000001"}}}})
    sit("V7: one gen differing at one t is a STOP (20)", 20, per={("wb13", "F"): {"v7": {150: {"gen": "1"}}}})
    for k in ("frame", "pc", "dmacon", "bplcon0", "color00", "dsk", "chng", "gen"):   # the literal eight: a script that reads fewer must fail here
        rc, out, sec = sitting(per={("capricorn", "F"): {"v7": {100: {k: "X9"}}}})
        case("V7 reads the field %s (a difference there is a STOP)" % k, rc == 20 and agree(sec, rc, out) and sec is not None, "rc %d" % rc)
    # --- V8
    for k in ("dsk_overflows", "dsk_underruns", "fifo_empty_drains", "tx_stalls", "uart_rx_overruns", "wt_failures"):   # the literal six
        rc, out, sec = sitting(per={("sota", "F"): {"counters": {100: {k: 1}}}})
        case("V8: %s higher in one F window caps the result at tier 2 (S1 = a): exit 10" % k, rc == 10 and agree(sec, rc, out) and sec is not None, "rc %d" % rc)
    rc, out, sec = sitting(per={("sota", "S"): {"counters": {100: {"tx_stalls": 3}}}, ("sota", "F"): {"counters": {100: {"tx_stalls": 3}}}})
    case("V8: equal counters in both arms are not a violation (tier 1)", rc == 0 and agree(sec, rc, out) and sec is not None)
    rc, out, sec = sitting(per={("sota", "S"): {"counters": {100: {"dsk_overflows": 5}}}, ("sota", "F"): {"counters": {100: {"dsk_overflows": 2}}}})
    case("V8: a better counter in F is not a violation (tier 1)", rc == 0 and agree(sec, rc, out) and sec is not None)
    rc, out, sec = sitting(per={("sota", "F"): {"counters": {100: {"tx_stalls": 1}}}})
    case("V8: tx_stalls alone prints the line-length remark", any("line length of F may be the cause" in l for l in out) and rc == 10)
    # --- C5: max_step_cck
    rc, out, sec = sitting(per={("sota", "F"): {"mscck": {100: 57884}}})
    case("C5: a window at 57,884 prints no trigger line", not any("trigger 1 fired" in l for l in out) and rc == 0 and agree(sec, rc, out) and sec is not None)
    rc, out, sec = sitting(per={("sota", "F"): {"mscck": {100: 57885}}})
    case("C5: a window at 57,885 prints 'R-FQ-BOARD trigger 1 fired'", any("trigger 1 fired" in l for l in out) and rc == 0)
    case("C5: min(ratio_F) and the S >= 99 floor are printed", any("min(ratio_F)" in l for l in out) and any("floor" in l for l in out))
    # --- roles from the banners, picocom, cut tail
    rc, out, sec = sitting(per={(tk, ro): {"picocom": True} for tk in ("sota", "capricorn", "wb13") for ro in ("S", "F")}, grammar=True)
    case("picocom's header and trailer are removed (not board output): tier 1", rc == 0 and agree(sec, rc, out) and sec is not None, "rc %d: %s" % (rc, [l for l in out if "INVALID" in l or "STOP" in l][:2]))
    rc, out, sec = sitting(per={("sota", "F"): {"cut_tail": True}, ("capricorn", "S"): {"cut_tail": True}}, grammar=True)
    case("the cut tail (an unterminated last line) is set aside: tier 1", rc == 0 and agree(sec, rc, out) and sec is not None, "rc %d: %s" % (rc, [l for l in out if "INVALID" in l or "STOP" in l][:2]))
    # roles read from the banners, not from the order of the files
    tmp = tempfile.mkdtemp(prefix="r0543_st.")
    ps = []
    order = [("wb13", "F", WB, 200), ("capricorn", "S", CAP, 205), ("sota", "F", SOTA, 180), ("wb13", "S", WB, 200), ("sota", "S", SOTA, 180), ("capricorn", "F", CAP, 205)]
    for i, (tk, role, disk, stop) in enumerate(order):
        p = os.path.join(tmp, "zz%d.log" % i)
        open(p, "w").write(capture_text(role, disk, {t: W(ratio=(90 if role == "S" else 100)) for t in range(5, stop + 1, 5)}, stop))
        ps.append(p)
    out = []
    rc = evaluate_benchmark(ps, out=out.append, grammar=False)
    r = second_reader(["benchmark"] + ps, {"DFR_NO_GRAMMAR": "1"})
    case("roles and titles are read from the banners (any order of files): tier 1", rc == 0 and r is not None and r[0] == 0, "rc %d, second %s" % (rc, r[0] if r else None))
    for p in ps:
        os.remove(p)
    os.rmdir(tmp)
    # --- picocom's text and the cut tail, read directly from load()
    tmpp = tempfile.mkdtemp(prefix="r0543_pc.")
    pp = os.path.join(tmpp, "pc.log")
    open(pp, "w").write(capture_text("F", SOTA, {t: W(ratio=100) for t in range(5, 185, 5)}, 180, picocom=True))
    cpp = load(pp)
    case("load(): picocom's header and trailer are removed from the body and noted (2 notes)", "picocom" not in cpp["body"] and "Terminating" not in cpp["body"] and len(cpp["pico"]) == 2 and cpp["tail"] == "", str(cpp["pico"]))
    open(pp, "w").write(capture_text("F", SOTA, {t: W(ratio=100) for t in range(5, 185, 5)}, 180, cut_tail=True))
    cpp = load(pp)
    case("load(): the cut tail (an unterminated last line) is set aside, not read", cpp["tail"].startswith("[R0449 KS] t=999s") and "t=999s" not in cpp["body"] and all(t != 999 for t, _ in cpp["status"]))
    os.remove(pp)
    os.rmdir(tmpp)
    # --- the write test
    def wt(over7=None, over8=None, walk1="dirs=33 errors=0 unref=0 bmx=0", walk2="dirs=33 errors=0 unref=0 bmx=0", stop8=60, sha=None):
        tmp = tempfile.mkdtemp(prefix="r0543_wt.")
        ws7 = {t: W(ratio=100) for t in range(5, 256, 5)}
        ws8 = {t: W(ratio=100) for t in range(5, stop8 + 1, 5)}
        c7 = {"counters": {255: {"wt_commits": 26, "wt_sectors": 26}}, "v7": {255: {"gen": "26"}}, "run_end": True}
        # gen and the wt counters are cumulative: only the last line is read for boot 7
        c7.update(over7 or {})
        c8 = {"run_end": True}
        c8.update(over8 or {})
        p7, p8, q1, q2 = (os.path.join(tmp, x) for x in ("b7.log", "b8.log", "w1.txt", "w2.txt"))
        open(p7, "w").write(capture_text("F", "wbtest.adf", ws7, 255, **c7))
        open(p8, "w").write(capture_text("F", "wbtest.adf", ws8, stop8, **c8))
        open(q1, "w").write(walk1 + "\n")
        open(q2, "w").write(walk2 + "\n")
        extra = []
        if sha:
            sp = os.path.join(tmp, "sha1.txt")
            open(sp, "w").write(sha + "\n")
            extra = [sp]
        out = []
        rc = evaluate_w([p7, p8, q1, q2] + extra, out=out.append, grammar=False)
        r = second_reader(["w", p7, p8, q1, q2] + extra, {"DFR_NO_GRAMMAR": "1"})
        nsecond[0] += 1
        for f in os.listdir(tmp):
            os.remove(os.path.join(tmp, f))
        os.rmdir(tmp)
        return rc, out, r

    rc, out, r = wt()
    case("the write test: gen=26 wt_commits=26 wt_sectors=26, walkers clean, boot 8 quiet: PASS (0)", rc == 0 and r is not None and r[0] == 0, "rc %d, second %s" % (rc, r[0] if r else None))
    rc, out, r = wt(over7={"counters": {255: {"wt_commits": 26, "wt_sectors": 26}}, "v7": {255: {"gen": "25"}}})
    case("the write test: gen=25 is a FAIL (1)", rc == 1 and r is not None and r[0] == 1)
    rc, out, r = wt(over7={"counters": {255: {"wt_commits": 26, "wt_sectors": 26, "wt_failures": 1}}, "v7": {255: {"gen": "26"}}})
    case("the write test: wt_failures=1 is a FAIL (1)", rc == 1 and r is not None and r[0] == 1)
    rc, out, r = wt(walk1="dirs=32 errors=0 unref=0 bmx=0")
    case("the write test: dirs=32 is a FAIL (1)", rc == 1 and r is not None and r[0] == 1)
    rc, out, r = wt(walk2="dirs=33 errors=1 unref=0 bmx=0")
    case("the write test: a walker error after boot 8 is a FAIL (1)", rc == 1 and r is not None and r[0] == 1)
    rc, out, r = wt(over8={"v7": {30: {"gen": "1"}}})
    case("the write test: a gen other than 0 on a boot-8 line is a FAIL (1)", rc == 1 and r is not None and r[0] == 1)
    rc, out, r = wt(stop8=55)
    case("the write test: a boot 8 shorter than t=60 is not complete (an F capture: STOP, 1)", rc == 1 and r is not None and r[0] == 1)
    rc, out, r = wt(sha="e59b19eb1723f7853421ffb463f003e62ad7b5a536cb7d4183c72ef76d9b74b4  card_r0543_1.adf")
    case("the write test: the card file's sha is recorded, not judged (PASS)", rc == 0 and r is not None and r[0] == 0)
    # --- the optional boots
    def opt(**kw):
        tmp = tempfile.mkdtemp(prefix="r0543_o.")
        p = os.path.join(tmp, "o.log")
        stop = kw.pop("stop", 60)
        open(p, "w").write(capture_text(kw.pop("role", "F"), "Bubble Bobble.adf", {t: W(ratio=100) for t in range(5, stop + 1, 5)}, stop, run_end=True, **kw))
        out = []
        rc = evaluate_o([p], out=out.append, grammar=False)
        r = second_reader(["o", p], {"DFR_NO_GRAMMAR": "1"})
        nsecond[0] += 1
        os.remove(p)
        os.rmdir(tmp)
        return rc, out, r
    rc, out, r = opt()
    case("an optional boot complete to t=60 with an F banner and no WARNING: OK (0)", rc == 0 and r is not None and r[0] == 0)
    rc, out, r = opt(warn=True)
    case("an optional boot with a WARNING: not OK (1)", rc == 1 and r is not None and r[0] == 1)
    rc, out, r = opt(stop=55)
    case("an optional boot that stops before t=60 (and its run-end block) is incomplete: not OK (1)", rc == 1 and r is not None and r[0] == 1)
    rc, out, r = opt(role="S")
    case("an optional boot with an S banner: not OK (1)", rc == 1 and r is not None and r[0] == 1)
    rc, out, r = opt(mscck={50: 57885})
    case("an optional boot is read for max_step_cck the same way: the trigger line at 57,885", any("trigger 1 fired" in l for l in out) and rc == 0)
    # --- the script on malformed input
    tmpm = tempfile.mkdtemp(prefix="r0543_st.")
    gp = os.path.join(tmpm, "garbage.log")
    open(gp, "wb").write(b"\x00\xff garbage, no banner\n[R0449 KS] t=5s ratio=x\n")
    r = subprocess.run([sys.executable, "-I", "-B", os.path.abspath(__file__), "benchmark"] + [gp] * 6, capture_output=True, text=True, env=dict(os.environ, DFR_NO_GRAMMAR="1"))
    case("the script rejects a malformed capture set (exit 20 or 21, no tier printed)", r.returncode in (20, 21) and "TIER" not in r.stdout, "rc %d" % r.returncode)
    r = subprocess.run([sys.executable, "-I", "-B", os.path.abspath(__file__), "benchmark", gp], capture_output=True, text=True)
    case("the script rejects a call with fewer than six captures (exit 2)", r.returncode == 2)
    os.remove(gp)
    os.rmdir(tmpm)
    case("the second reader answered %d cases (it is required: a selftest without it is no selftest)" % nsecond[0], nsecond[0] >= 60, str(nsecond[0]))
    # --- unit cases of the statistics
    case("median of an odd count", median([Fraction(3), Fraction(1), Fraction(2)]) == 2)
    case("median of an even count is the mean of the middle two", median([Fraction(4), Fraction(1), Fraction(3), Fraction(2)]) == Fraction(5, 2))
    case("a run of 2 windows is not a block", blocks_of([30, 35]) == [])
    case("a run of 3 and a run of 4 are one block each", blocks_of([30, 35, 40]) == [[30, 35, 40]] and blocks_of([30, 35, 40, 45]) == [[30, 35, 40, 45]])
    r8 = list(range(30, 70, 5))
    case("a run of 8 windows gives 4 sliding blocks of 5", blocks_of(r8) == [r8[i:i + 5] for i in range(4)])
    case("a gap of more than 5 s splits a run", [len(r_) for r_ in runs_of([30, 35, 40, 50, 55, 60])] == [3, 3])
    print("%d case(s), %d failed" % (n[0], len(fails)))
    return 1 if fails else 0


def main(argv):
    if argv and argv[0] == "--selftest":
        return selftest()
    grammar = not os.environ.get("DFR_NO_GRAMMAR")
    if argv and argv[0] == "benchmark" and len(argv) in (7, 8):
        paths, images = argv[1:7], (argv[7] if len(argv) == 8 else None)
        for p in paths + ([images] if images else []):
            if not os.path.isfile(p):
                print("no such file: %s" % p)
                return 2
        return evaluate_benchmark(paths, grammar=grammar, images=images)
    if argv and argv[0] == "w" and 5 <= len(argv) <= 7:
        for p in argv[1:]:
            if not os.path.isfile(p):
                print("no such file: %s" % p)
                return 2
        return evaluate_w(argv[1:], grammar=grammar)
    if argv and argv[0] == "o" and len(argv) in (2, 3):
        for p in argv[1:]:
            if not os.path.isfile(p):
                print("no such file: %s" % p)
                return 2
        return evaluate_o(argv[1:], grammar=grammar)
    print(__doc__.split("Validity")[0].strip())
    print("usage: default_flip_rule.py benchmark CAP x6 [BENCH_IMAGES.TXT] | w CAP7 CAP8 WALK1 WALK2 [SHA1 [SHA2]] | o CAP9 [CAP10] | --selftest")
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
