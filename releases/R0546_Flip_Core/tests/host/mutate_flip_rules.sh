#!/usr/bin/env bash
#
# mutate_flip_rules.sh - R0546 (ADR-0084 D12.4-D12.5; specs/flip_core.md 11.3; Gate 2 attempt 5 C-B1, C-B2, C-B3, C-B6) - THE MUTANTS of the sitting (b) rule
# script (flip_sitting_rule.py, the first reader). Each mutant is one edit of the script in a SCRATCH COPY of the directories it reads (R0542's, R0543's,
# R0544's and R0539's test hosts, this release's tests, tests/); --selftest is run with FSR_FAILFAST and the mutant must be KILLED (a failed case). The
# unmutated copy must pass first. An edit whose anchor is not found is an ERROR (exit 2), never a pass. The second reader (Perl) is not mutated here: the
# selftest compares it with the first on every case, so a mutant of the first that changes an outcome is also a disagreement. A kill must be a FAILED CASE
# ([FAIL] line); a mutant whose copy crashes is reported as CRASHED and fails the run (a crash proves nothing about the rule). Rows 2 and 3 have disjoint
# predicates (a statement with firmware_same: no / no statement), so exchanging them changes no outcome: that mutant is caught by the structural case
# (the ten rows in order), said on its line.
# Usage: bash mutate_flip_rules.sh      exit 0 iff the identity passes and every mutant is killed
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
export FM_ROOT="${ROOT}"
exec python3 -I - <<'PY'
import os, shutil, subprocess, sys, tempfile, atexit
ROOT = os.environ["FM_ROOT"]
W = tempfile.mkdtemp(prefix="r0546_fmut.")
atexit.register(lambda: shutil.rmtree(W, ignore_errors=True))
DIRS = ["tests", "releases/R0539_SMP_Flip/tests/host", "releases/R0542_Denise_Core1_Board/tests/host", "releases/R0543_Cores_Default_Flip/tests/host",
        "releases/R0544_Cores_Acceptance/tests/host", "releases/R0546_Flip_Core/tests/host", "releases/R0546_Flip_Core/tests/target"]
S = "releases/R0546_Flip_Core/tests/host/flip_sitting_rule.py"
def fresh():
    t = os.path.join(W, "t"); shutil.rmtree(t, ignore_errors=True)
    for d in DIRS:
        shutil.copytree(os.path.join(ROOT, d), os.path.join(t, d), ignore=shutil.ignore_patterns("cal_synthetic", "declared", "*.c", "*.h"))
    return t
def run(t):
    e = dict(os.environ); e["FSR_FAILFAST"] = "1"
    r = subprocess.run(["python3", "-I", "-B", os.path.join(t, S), "--selftest"], capture_output=True, text=True, env=e)
    return r.returncode, next((l.strip() for l in r.stdout.splitlines() if l.strip().startswith("[FAIL]")), r.stdout.strip().splitlines()[-1] if r.stdout.strip() else r.stderr.strip()[-120:])
def swap(a, b):
    """exchange the entries of rows a and b in the ROWS list (an entry runs from its '    (n, ' line to the next entry or the closing bracket)"""
    def f(s):
        i0 = s.index("ROWS = [\n") + len("ROWS = [\n"); i1 = s.index("\n]\n", i0) + 1
        body = s[i0:i1]; lines = body.split("\n")[:-1]; ents = []
        for l in lines:
            if l.startswith("    ("): ents.append([l])
            else: ents[-1].append(l)
        ix = {int(e[0][5:e[0].index(",")]): k for k, e in enumerate(ents)}
        ents[ix[a]], ents[ix[b]] = ents[ix[b]], ents[ix[a]]
        return s[:i0] + "\n".join("\n".join(e) for e in ents) + "\n" + s[i1:]
    return f
def rep(old, new):
    def f(s):
        if s.count(old) != 1: raise KeyError(old[:60])
        return s.replace(old, new)
    return f
MUT = [
    ("rows 2 and 3 reordered", swap(2, 3)), ("rows 4 and 5 reordered", swap(4, 5)), ("rows 5 and 6 reordered", swap(5, 6)), ("rows 6 and 7 reordered", swap(6, 7)),
    ("rows 7 and 8 reordered", swap(7, 8)), ("rows 8 and 9 reordered", swap(8, 9)), ("rows 1 and 2 reordered", swap(1, 2)), ("rows 9 and 10 reordered", swap(9, 10)),
    ("tier 3 not hard (C-B1)", rep('        if tier == 3:\n            hard.append(', '        if tier == 4:\n            hard.append(')),
    ("tier 2 not row 8 (C-B1)", rep('lambda f: f["tier"] == 2 or f["undetermined"]', 'lambda f: f["undetermined"]')),
    ("hage_ms bound strict at 2,000 (C-B1)", rep('if t >= WARM and v["hage_ms"] > HAGE_MAX_MS:', 'if t >= WARM and v["hage_ms"] >= HAGE_MAX_MS:')),
    ("hage_ms not judged (C-B1)", rep('or bool(f["hage_und"]) or', 'or')),
    ("the Oracle's FAIL made hard (C-B6)", rep('''            elif cls == "FAIL":
                ins.append(''', '''            elif cls == "FAIL":
                hard.append(''')),
    ("the Oracle's STOP made an instrument failure (C-B6)", rep('''            if cls == "STOP":
                hard.append(''', '''            if cls == "STOP":
                ins.append(''')),
    ("the Oracle's DAMAGED ignored (C-B6)", rep('''            elif cls == "DAMAGED":
                inval(key,''', '''            elif cls == "DAMAGED" and False:
                inval(key,''')),
    ("a repeat invalid again not a STOP (C-B3)", rep("        if key in repeated:", "        if key in repeated and False:")),
    ("the repeat bound counted over all boots (C-B3: per arm and title)", rep("        if key in repeated:", "        if repeated:")),
    ("throttled on an F boot an invalid boot, not hard", rep('''                hard.append("V4 %s: throttled above 0 on an F boot''', '''                inval("F:" + c["title"], "V4 %s: throttled above 0 on an F boot''')),
    ("lag_noticed ignored at row 10 (C-B2)", rep('if row == 10 and st is not None and st["lag_noticed"] == "yes":', 'if False:')),
    ("no statement read as a pass (row 3)", rep('(3, "no statement", "NOT A PASS", lambda f: f["st"] is None)', '(3, "no statement", "NOT A PASS", lambda f: False)')),
    ("F3's re-anchor deadline t = 60 moved to t = 65", rep('if not any(t <= 60 and v["fsync"] >= 1 for t, v in good):', 'if not any(t <= 65 and v["fsync"] >= 1 for t, v in good):')),
    ("F4 judged (fdrop climbing an instrument failure; A-Q4 is (b))", rep('''    for t, v in good:
        if v["mix"] != 0:''', '''    if good and good[-1][1]["fdrop"] > 1000:
        ins.append("F4 judged")
    for t, v in good:
        if v["mix"] != 0:''')),
    ("G changes the outcome (its mix an instrument failure; C-B1)", rep('''        gv = [v for _, v in ((t, flip_values(l)) for t, l in gc["status"]) if isinstance(v, dict)]''',
                                                                      '''        gv = [v for _, v in ((t, flip_values(l)) for t, l in gc["status"]) if isinstance(v, dict)]
        ins.extend(["G mix"] if gv and gv[-1].get("mix") else [])''')),
    ("the H boots not required", rep('''        for key in ("H:capricorn", "H:wb13"):
            inval(key,''', '''        for key in ():
            inval(key,''')),
    ("the machine check ignores src/hal files outside the list", rep("    out = [f for f in hal_files if f not in declared]", "    out = []")),
    ("the worst tearing read as the best", rep("key=TEAR.index)", "key=lambda w: -TEAR.index(w))")),
    ("fmis an instrument failure, not hard", rep('''        hard.append("F1 %s: fmis above 0''', '''        ins.append("F1 %s: fmis above 0''')),
    ("a statement without firmware_same accepted (C-B3)", rep('    for k in KEYS:\n        if k not in d:', '    for k in KEYS[:-1]:\n        if k not in d:')),
]
t = fresh()
rc, msg = run(t)
print("  [%s] identity: the unmutated copy passes its --selftest (%s)" % ("PASS" if rc == 0 else "FAIL", msg[:90]))
bad = rc != 0
for name, f in MUT:
    t = fresh(); p = os.path.join(t, S); s = open(p).read()
    try:
        s2 = f(s)
    except (KeyError, StopIteration, ValueError) as e:
        print("  [ERROR] mutant '%s': the anchor is not found (%s)" % (name, e)); sys.exit(2)
    if s2 == s:
        print("  [ERROR] mutant '%s': the edit changed nothing" % name); sys.exit(2)
    open(p, "w").write(s2)
    rc, msg = run(t)
    clean = msg.startswith("[FAIL]")                 # a kill must be a failed CASE; a crash (a syntax error, an exception) is reported, not counted
    print("  [%s] mutant '%s' %s" % ("PASS" if (rc != 0 and clean) else "FAIL", name, ("KILLED: " + msg[:150]) if (rc != 0 and clean) else ("CRASHED, not a case kill: " + msg[:150]) if rc != 0 else "SURVIVED"))
    bad = bad or rc == 0 or not clean
print("mutate_flip_rules: %d mutants, %s" % (len(MUT), "every one killed" if not bad else "FAILURES above"))
sys.exit(1 if bad else 0)
PY
