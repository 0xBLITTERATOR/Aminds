#!/usr/bin/env bash
#
# R0544 (specs/cores_acceptance.md 2.7; ADR-0083 D1, A5: the mutant runner included) - THE MUTANTS of the speedup reading: M1-M16 of the specification plus P1-P2
# (the Perl second reader). R0535-R0540's pattern: a scratch copy of speedup_reading.py and speedup_reading_2.sh, ONE change, run the script's --selftest, record WHICH
# case failed, discard. A mutant is KILLED only if a case it TARGETS is among the failures (the NAMED column); a kill by another case alone is NOT-TARGETED and fails the run.
# The unmutated copy must pass FIRST (no failed case). An edit whose anchor is not found, or found a different number of times, is an ERROR of the runner (exit 2), never a pass.
# The scratch copy lives under TMPDIR; the repository is read (the frozen scripts it imports, git objects) and never modified. The copies import the frozen scripts through
# R0544_ROOT and the Perl reader through R0544_SECOND, both set here.
#
# Usage: bash mutate_speedup_reading.sh [repo-root] [id ...]      exit 0 every mutant killed by its target, 1 otherwise, 2 a runner error
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${1:-${HERE}/../../../..}" && pwd)"
shift || true
export MS_ROOT="${ROOT}" MS_HERE="${HERE}" MS_ONLY="$*"
exec python3 -I - <<'PYEOF'
import os, re, shutil, subprocess, sys, tempfile, atexit

ROOT, HERE = os.environ["MS_ROOT"], os.environ["MS_HERE"]
ONLY = set(os.environ.get("MS_ONLY", "").split())
W = tempfile.mkdtemp(prefix="r0544_mut.")
atexit.register(lambda: shutil.rmtree(W, ignore_errors=True))
PY, PL = os.path.join(W, "speedup_reading.py"), os.path.join(W, "speedup_reading_2.sh")


def fresh():
    shutil.copy(os.path.join(HERE, "speedup_reading.py"), PY)
    shutil.copy(os.path.join(HERE, "speedup_reading_2.sh"), PL)


def edit(path, old, new, count=1):
    s = open(path, encoding="utf-8").read()
    c = s.count(old)
    if c != count:
        print("ERROR (runner, not a pass): anchor found %d time(s), want %d, in %s:\n%s" % (c, count, os.path.basename(path), old))
        sys.exit(2)
    open(path, "w", encoding="utf-8").write(s.replace(old, new))


def selftest():
    e = dict(os.environ)
    e["R0544_ROOT"], e["R0544_SECOND"] = ROOT, PL
    r = subprocess.run([sys.executable, "-I", "-B", PY, "--selftest"], capture_output=True, text=True, env=e, timeout=900)
    out = r.stdout + r.stderr
    return r.returncode, [m.strip() for m in re.findall(r"^\s+\[FAIL\] (.*)$", out, re.M)], out


# id, description, (file, old, new, count), the case-name prefixes that target it
M = [
    ("M1", "late == fields becomes late >= fields - 1", (PY, 'return "exact" if w["late"] == w["fields"] else "paced"', 'return "exact" if w["late"] >= w["fields"] - 1 else "paced"', 1), ["C4"]),
    ("M2", "the floor computed ratio_R / ratio_C", (PY, 'Fraction(wC["ratio"], wR["ratio"])', 'Fraction(wR["ratio"], wC["ratio"])', 2), ["C1", "C2", "C3"]),
    ("M3", "the headline as the median of the per-window floors, not the mean quotient", (PY, '"floor": mC / mR,', '"floor": r40.median(per),', 1), ["C1"]),
    ("M4", "the control's median tolerance 1 becomes 3", (PY, "TOL_MED = 1 ", "TOL_MED = 3 ", 1), ["C7"]),
    ("M5", "the control windows taken where either is exact", (PY, 'klass(P[t]) == "exact" and klass(S[t]) == "exact"]', 'klass(P[t]) == "exact" or klass(S[t]) == "exact"]', 1), ["C7"]),
    ("M6", "A2 (C exact) removed", (PY, "        if exC:\n", "        if False:\n", 1), ["C3"]),
    ("M7", "the control's minimum windows 5 becomes 1", (PY, "MIN_CTL = 5 ", "MIN_CTL = 1 ", 1), ["C7"]),
    ("M8", "the role read from the file name, not the banner", (PY, 'c["role"] = names.get(c["name"])', 'c["role"] = os.path.basename(c["path"]).split("_")[-1][0] if os.path.basename(c["path"]).startswith("cap_") else names.get(c["name"])', 1), ["C6"]),
    ("M9", "the heavy-phase window set 185-200 becomes 185-205", (PY, "HEAVY = range(185, 201, 5)", "HEAVY = range(185, 206, 5)", 1), ["C1"]),
    ("M10", "fields > 0 removed", (PY, ' or w["throttled"] != 0 or w["fields"] == 0:', ' or w["throttled"] != 0:', 1), ["C5"]),
    ("M11", "the V6 git check (C is the shipped machine) removed", (PY, '    if o["shipped"]:\n        same, err', '    if False:\n        same, err', 1), ["C8"]),
    ("M12", "the 'no speedup shown' words removed", (PY, '        if d["value"] < 1:\n            d["label"] += " - " + NO_SPEEDUP', '        if False:\n            d["label"] += " - " + NO_SPEEDUP', 1), ["C2"]),
    ("M13", "R paced still prints a quotient", (PY, 'd["label"] = "R paced: no speedup"', 'd["label"] = "speedup %s" % r40.dec(Fraction(wC["ratio"], wR["ratio"]), 3)', 1), ["C4"]),
    ("M14", "the READING scope words removed", (PY, "does NOT cover R's own repeatability (one R boot per title) or R0460's 6.3 % layout lottery; ", "", 1), ["C12"]),
    ("M15", "'report to Francesco' replaced by 'repeat'", (PY, 'REPORT = "report to Francesco;', 'REPORT = "repeat the boot;', 1), ["C14", "C6", "C8"]),
    ("M16", "the floor label removed from the headline", (PY, "FLOOR (at least) = mean_C / mean_R", "FLOOR = mean_C / mean_R", 1), ["C1"]),
    ("P1", "the second reader's quotient inverted (R over C)", (PL, "Math::BigRat->new($cr) / Math::BigRat->new($rr)", "Math::BigRat->new($rr) / Math::BigRat->new($cr)", 3), ["C1", "C2", "C3", "C5", "C6", "C7", "C10", "C13"]),
    ("P2", "the second reader's exact test late == fields becomes late < fields", (PL, "my $re = ($rl == $rf), my $ce = ($cl == $cf);", "my $re = ($rl < $rf), my $ce = ($cl == $cf);", 1), ["C1", "C2", "C3", "C5", "C6", "C7", "C10", "C13"]),
]

fresh()
rc, fails, out = selftest()
if rc != 0 or fails:
    print("BASELINE: the unmutated copy FAILS (%d failed case(s)): %s" % (len(fails), fails[:5]))
    print(out[-800:])
    sys.exit(1)
print("BASELINE: the unmutated copy passes (%s)" % out.strip().splitlines()[-1])
bad = 0
n = 0
for mid, desc, (path, old, new, cnt), targets in M:
    if ONLY and mid not in ONLY:
        continue
    fresh()
    edit(path, old, new, cnt)
    rc, fails, out = selftest()
    n += 1
    named = [f for f in fails if any(f.startswith(t) for t in targets)]
    if named:
        verdict = "KILLED"
    elif fails:
        verdict = "NOT-TARGETED"
        bad += 1
    else:
        verdict = "SURVIVED"
        bad += 1
    print("%-3s %-13s %s: %s [named: %s; failed %d: %s]" % (mid, verdict, desc, "target %s" % "/".join(targets), named[0][:60] if named else "-", len(fails), "; ".join(f[:34] for f in fails[:3])))
print("%d mutant(s) run, %d not killed by their target" % (n, bad))
sys.exit(1 if bad else 0)
PYEOF
