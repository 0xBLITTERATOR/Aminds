#!/usr/bin/env python3
"""lottery_reading.py - R0546 Gate 4 finding B1-HANG, THE LAYOUT LOTTERY's reading (Francesco, 2026-10-18, verbatim: "ok test con più disposizioni";
releases/R0546_Flip_Core/docs/gate4_lottery.md). The FIRST reader; the second is lottery_reading_2.sh (Perl, Math::BigInt/BigRat, no shared code).

It reads the 32 captures r0546_lu00_sota.log .. r0546_lu15_sota.log (arm U: the F kernel at placements 00-15; u00 IS F) and r0546_lx00_sota.log ..
r0546_lx15_sota.log (arm X: F with D9's change, the candidate fix, at the same placements), and prints per variant: the banner check (exactly one boot,
the variant's 13-character name - u00: r0546-bench-f, uNN: r0546-lot-uNN, xNN: r0546-lot-xNN - and F's configuration string), the outcome (REACHED
t=100 or more, or STOPPED after the last status line t=...), and the FATAL and WARNING line counts; then the counts and THE INTERPRETATION DECLARED
BEFORE ANY CAPTURE (gate4_lottery.md section 6), with its exact arithmetic:
    FIX SHOWN            U >= 2 stops and X = 0 stops
    FIX NOT SHOWN        X >= 1 stop
    INCONCLUSIVE         U = 0, or U = 1 with X = 0
A verdict is printed only when all 32 captures are present and valid; before that the reading is PENDING (an X stop already fixes FIX NOT SHOWN,
and says so). Nothing else is judged.

Parsing (the second reader's, independently written): NUL and CR bytes removed, latin-1, lines; the banner "=== Aminds IMAGE: <name> [<config>] ===";
a status line holds "[R0449 KS] t=<n>s frame=<m>"; a FATAL (WARNING) line is any line containing FATAL (WARNING). REACHED iff the largest t is >= 100;
otherwise STOPPED after that t (STOPPED before t=5 if no status line came).

Usage: lottery_reading.py [--dir DIR]          read the captures (DIR defaults to /home/francesco/projects/Aminds/logs)
       lottery_reading.py --table              the declared arithmetic for X = 0 and U = 0..16
       lottery_reading.py --selftest           synthetic captures through both readers; their outputs must be byte-identical and each case's verdict as declared
Exit: 0 FIX SHOWN, 3 FIX NOT SHOWN, 4 INCONCLUSIVE, 6 PENDING, 2 usage or self-test failure.
"""
import os, re, sys, subprocess, tempfile, shutil
from fractions import Fraction
from math import comb

FCFG = "layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on disk=State of the Art (Spaceballs).adf"
N = 16
REACH = 100
VARIANTS = ["u%02d" % i for i in range(N)] + ["x%02d" % i for i in range(N)]
BANNER = re.compile(r"=== Aminds IMAGE: (\S+) \[(.*)\] ===")
STATUS = re.compile(r"\[R0449 KS\] t=(\d+)s frame=(\d+)")


def want_name(v):
    return "r0546-bench-f" if v == "u00" else "r0546-lot-" + v


def dec(fr):
    """a Fraction in [0, 1] as 0.dddddd, rounded half up, by integer arithmetic (the second reader's rule)"""
    q = (fr.numerator * 2000000 + fr.denominator) // (2 * fr.denominator)
    return "%d.%06d" % (q // 1000000, q % 1000000)


def frac(fr):
    return "%d/%d" % (fr.numerator, fr.denominator)


def read_one(path, v):
    if not os.path.exists(path):
        return {"valid": False, "banner": "MISSING", "outcome": "-", "t": None, "stop": None, "fatal": 0, "warn": 0}
    raw = open(path, "rb").read().replace(b"\x00", b"").replace(b"\r", b"")
    lines = raw.decode("latin-1").split("\n")
    banners = [m for m in (BANNER.search(l) for l in lines) if m]
    ts = [int(m.group(1)) for m in (STATUS.search(l) for l in lines) if m]
    fatal = sum(1 for l in lines if "FATAL" in l)
    warn = sum(1 for l in lines if "WARNING" in l)
    r = {"fatal": fatal, "warn": warn, "t": max(ts) if ts else None}
    if len(banners) != 1:
        r.update(valid=False, banner="INVALID(%d banners)" % len(banners), outcome="-", stop=None)
        return r
    name, cfg = banners[0].group(1), banners[0].group(2)
    if name != want_name(v):
        r.update(valid=False, banner="INVALID(name %s, want %s)" % (name, want_name(v)), outcome="-", stop=None)
        return r
    if cfg != FCFG:
        r.update(valid=False, banner="INVALID(configuration not F's)", outcome="-", stop=None)
        return r
    r.update(valid=True, banner="ok(%s)" % name)
    if ts and max(ts) >= REACH:
        r.update(outcome="REACHED t=%d" % max(ts), stop=False)
    elif ts:
        r.update(outcome="STOPPED after t=%d" % max(ts), stop=True)
    else:
        r.update(outcome="STOPPED before t=5 (no status line)", stop=True)
    return r


def arithmetic(u, x):
    out = []
    ref = Fraction(4, 5) ** N
    out.append("  the plan's reference: p = 1/5; P(no X stop in %d placements | the change does nothing) = (4/5)^%d = %s = %s" % (N, N, frac(ref), dec(ref)))
    p = Fraction(u, N)
    plug = (1 - p) ** N
    out.append("  plug-in from U: p = %d/%d; (1 - p)^%d = %s = %s" % (u, N, N, frac(plug), dec(plug)))
    s = u + x
    fis = sum((Fraction(comb(N, s - j) * comb(N, j), comb(2 * N, s)) for j in range(0, x + 1) if s - j <= N), Fraction(0))
    out.append("  Fisher, one-sided, conditional on the %d stop(s) among %d placements: P(X stops <= %d | the change does nothing) = %s = %s" % (s, 2 * N, x, frac(fis), dec(fis)))
    return out


def meaning(verdict, u, x, stopped_u, u00):
    if verdict == "FIX SHOWN":
        return ["the unfixed kernel stopped in %d of %d placements (%s), the candidate in none of %d. Read the strength in the arithmetic above: at U = %d the" % (u, N, " ".join(stopped_u), N, u),
                "plug-in and Fisher figures are the chance that a change doing nothing would look like this. It shows the change hides the stop in every",
                "placement tried; it does not name the defect, and the product fix still needs an ADR-0056 annotation and Francesco's decision."]
    if verdict == "FIX NOT SHOWN":
        return ["the candidate stopped in %d placement(s): D9's change does not remove the stop, it moves where it appears (as D4, D9, D10 and D10r" % x,
                "moved it). It is not a fix; the defect is still to be found."]
    if verdict == "INCONCLUSIVE (U = 0)":
        return ["the unfixed kernel stopped in no placement, variant 0 (F, which stopped in every earlier boot) included: the stop did not reproduce",
                "at this sitting, so the test says nothing about the fix. What changed (card, firmware, power, the kernels copied) is the question."]
    if verdict == "INCONCLUSIVE (U = 1)":
        return ["the stop reproduced in one placement only (%s)%s. With p near 1/16, sixteen clean X placements are expected by chance" % (" ".join(stopped_u), "" if u00 else ", not in variant 0"),
                "((15/16)^16 = 0.356): no evidence for or against the fix."]
    return []


def read_all(d):
    rows = {v: read_one(os.path.join(d, "r0546_l%s_sota.log" % v), v) for v in VARIANTS}
    out = ["R0546 layout lottery reading - captures in %s (the rule declared before capture: docs/gate4_lottery.md section 6)" % d,
           "variant capture banner outcome FATAL WARNING"]
    for v in VARIANTS:
        r = rows[v]
        out.append("%s r0546_l%s_sota.log %s %s FATAL=%d WARNING=%d" % (v, v, r["banner"], r["outcome"], r["fatal"], r["warn"]))
    vu = [v for v in VARIANTS[:N] if rows[v]["valid"]]; vx = [v for v in VARIANTS[N:] if rows[v]["valid"]]
    su = [v for v in vu if rows[v]["stop"]]; sx = [v for v in vx if rows[v]["stop"]]
    u, x = len(su), len(sx)
    out.append("counts: U valid=%d stops=%d (%s); X valid=%d stops=%d (%s)" % (len(vu), u, " ".join(su) or "none", len(vx), x, " ".join(sx) or "none"))
    r0 = rows["u00"]
    out.append("variant 0 (u00 = F, the known-stopping build): %s" % (r0["outcome"] if r0["valid"] else "not read (" + r0["banner"] + ")"))
    out.append("arithmetic (declared before capture):")
    out.extend(arithmetic(u, x))
    complete = len(vu) == N and len(vx) == N
    if not complete:
        bad = [v for v in VARIANTS if not rows[v]["valid"]]
        verdict = "PENDING"
        out.append("verdict: PENDING - %d of %d captures valid; missing or invalid: %s%s" % (len(vu) + len(vx), 2 * N, " ".join(bad),
                   "; already determined: FIX NOT SHOWN (an X stop)" if x >= 1 else ""))
        code = 6
    else:
        if x >= 1:
            verdict, code = "FIX NOT SHOWN", 3
        elif u >= 2:
            verdict, code = "FIX SHOWN", 0
        elif u == 0:
            verdict, code = "INCONCLUSIVE (U = 0)", 4
        else:
            verdict, code = "INCONCLUSIVE (U = 1)", 4
        out.append("verdict: %s" % verdict)
        for l in meaning(verdict, u, x, su, r0["stop"]):
            out.append("  " + l)
    out.append("canonical: u=%d x=%d valid=%d verdict=%s" % (u, x, len(vu) + len(vx), verdict.replace(" ", "_")))
    return out, code


def table():
    out = ["R0546 layout lottery - the declared arithmetic for X = 0 stops (N = %d placements per arm)" % N, "U plug-in(1-U/16)^16 Fisher(all U stops in U) verdict"]
    for u in range(N + 1):
        p = (1 - Fraction(u, N)) ** N
        f = Fraction(comb(N, u), comb(2 * N, u))
        v = "FIX_SHOWN" if u >= 2 else ("INCONCLUSIVE(U=0)" if u == 0 else "INCONCLUSIVE(U=1)")
        out.append("%d %s %s %s" % (u, dec(p), dec(f), v))
    return out


def synth(d, v, kind):
    """kind: reach | stopNN | nobanner | twoboots | wrongname | wrongcfg | nostatus | fatal | missing"""
    if kind == "missing":
        return
    name = want_name(v)
    if kind == "wrongname":
        name = "r0546-lot-u99" if v != "u99" else "r0546-lot-u98"
    cfg = FCFG if kind != "wrongcfg" else FCFG.replace("flip-cut=on ", "")
    hdr = "picocom v3.1\r\n\x00\r\n=== Aminds IMAGE: %s [%s] ===\r\n[BOOT] 1-2 entry reached\r\n" % (name, cfg)
    if kind == "nobanner":
        hdr = "picocom v3.1\r\n[BOOT] 1-2 entry reached\r\n"
    body = ""
    last = 120 if kind in ("reach", "fatal", "twoboots") else (int(kind[4:]) if kind.startswith("stop") else 0)
    if kind != "nostatus":
        for t in range(5, last + 1, 5):
            body += "[R0449 KS] t=%ds frame=%d pc=$0000126A ratio=100 flip: on n=5 cut=1\r\n" % (t, t * 50 + 6)
            if t == 40:
                body += "[R0449 KS] t=4\x00\x00"   # wire damage, as D4's capture shows
                body += "\r\n"
    if kind == "fatal":
        body += "[SMP] FATAL core 2 synthetic\r\nWARNING flip-stall pending=3 fields=50\r\nWARNING flip-stall again\r\n"
    if kind == "twoboots":
        body = body + hdr + body
    open(os.path.join(d, "r0546_l%s_sota.log" % v), "w", encoding="latin-1", newline="").write(hdr + body + "\r\nTerminating...\r\n")


CASES = [   # (label, {variant: kind} overrides on all-reach, expected canonical verdict, exit)
    ("all reach", {}, "INCONCLUSIVE_(U_=_0)", 4),
    ("F alone stops", {"u00": "stop75"}, "INCONCLUSIVE_(U_=_1)", 4),
    ("one U stops, not F", {"u07": "stop75"}, "INCONCLUSIVE_(U_=_1)", 4),
    ("two U stop, X clean", {"u00": "stop75", "u05": "stop40"}, "FIX_SHOWN", 0),
    ("eight U stop, X clean", {"u%02d" % i: "stop75" for i in range(0, 16, 2)}, "FIX_SHOWN", 0),
    ("U stops, one X stops", {"u00": "stop75", "u03": "stop75", "x09": "stop80"}, "FIX_NOT_SHOWN", 3),
    ("U clean, one X stops", {"x00": "stop75"}, "FIX_NOT_SHOWN", 3),
    ("t=100 exactly is reached", {"u02": "stop100", "u00": "stop75"}, "INCONCLUSIVE_(U_=_1)", 4),
    ("t=95 is a stop", {"u02": "stop95", "u00": "stop75"}, "FIX_SHOWN", 0),
    ("no status line is a stop", {"u04": "nostatus", "u00": "stop75"}, "FIX_SHOWN", 0),
    ("FATAL and WARNING counted, reached", {"u06": "fatal"}, "INCONCLUSIVE_(U_=_0)", 4),
    ("a missing capture: pending", {"x15": "missing"}, "PENDING", 6),
    ("missing plus an X stop: pending, already determined", {"x14": "missing", "x01": "stop75"}, "PENDING", 6),
    ("no banner: invalid, pending", {"u03": "nobanner"}, "PENDING", 6),
    ("two boots in one file: invalid", {"x03": "twoboots"}, "PENDING", 6),
    ("wrong name: invalid", {"u01": "wrongname"}, "PENDING", 6),
    ("u00 named r0546-lot-u00 is wrong", {"u00": "wrongname"}, "PENDING", 6),
    ("configuration not F's: invalid", {"x08": "wrongcfg"}, "PENDING", 6),
    ("all U stop, X clean", {"u%02d" % i: "stop75" for i in range(16)}, "FIX_SHOWN", 0),
]


def selftest():
    here = os.path.dirname(os.path.abspath(__file__))
    second = os.path.join(here, "lottery_reading_2.sh")
    base = os.environ.get("LOT_TMP") or os.environ.get("TMPDIR") or "/tmp"
    tmp = tempfile.mkdtemp(prefix="r0546_lotread.", dir=base)
    fails = 0
    try:
        for i, (lab, over, want, wcode) in enumerate(CASES):
            d = os.path.join(tmp, "c%02d" % i); os.mkdir(d)
            for v in VARIANTS:
                synth(d, v, over.get(v, "reach"))
            if over.get("u00") == "wrongname":
                synth(d, "u00", "reach")
                p = os.path.join(d, "r0546_lu00_sota.log"); s = open(p, encoding="latin-1").read().replace("r0546-bench-f", "r0546-lot-u00")
                open(p, "w", encoding="latin-1", newline="").write(s)
            o1, c1 = read_all(d)
            t1 = "\n".join(o1) + "\n"
            r2 = subprocess.run(["bash", second, "--dir", d], capture_output=True)
            t2 = r2.stdout.decode("latin-1")
            canon = [l for l in o1 if l.startswith("canonical:")][0]
            ok = (t1 == t2) and (c1 == r2.returncode == wcode) and canon.endswith("verdict=" + want)
            if over.get("u06") == "fatal":
                ok = ok and any(l.startswith("u06 ") and "FATAL=1 WARNING=2" in l for l in o1)
            print("  [%s] case %02d %s: %s, exit %d/%d (want %s, %d); readers %s" % ("PASS" if ok else "FAIL", i, lab, canon, c1, r2.returncode, want, wcode,
                                                                                 "byte-identical" if t1 == t2 else "DIFFER"))
            if not ok:
                fails += 1
                if t1 != t2:
                    for a, b in zip(t1.split("\n"), t2.split("\n")):
                        if a != b:
                            print("    py: %s\n    pl: %s" % (a, b)); break
        tt1 = "\n".join(table()) + "\n"
        r2 = subprocess.run(["bash", second, "--table"], capture_output=True)
        okt = tt1 == r2.stdout.decode("latin-1") and r2.returncode == 0
        print("  [%s] the declared table: readers %s" % ("PASS" if okt else "FAIL", "byte-identical" if okt else "DIFFER"))
        fails += 0 if okt else 1
    finally:
        shutil.rmtree(tmp)
    print("=== %s: %d cases + the table ===" % ("SELFTEST PASS" if fails == 0 else "SELFTEST FAIL (%d)" % fails, len(CASES)))
    return 0 if fails == 0 else 2


def main(argv):
    if argv[1:2] == ["--selftest"]:
        return selftest()
    if argv[1:2] == ["--table"]:
        print("\n".join(table())); return 0
    d = "/home/francesco/projects/Aminds/logs"
    if argv[1:2] == ["--dir"] and len(argv) == 3:
        d = argv[2]
    elif len(argv) != 1:
        print(__doc__); return 2
    out, code = read_all(d)
    print("\n".join(out))
    return code


if __name__ == "__main__":
    sys.exit(main(sys.argv))
