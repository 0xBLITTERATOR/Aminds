#!/usr/bin/env bash
#
# mutate_scroll_reading.sh - R0551 (specs/scroll_delayed_load.md section 8.2): THE MUTANTS of the scroll sitting's rule script (scroll_sitting_reading.py, the first
# reader). Each mutant is one edit of the script in a SCRATCH COPY of the files it reads (R0539's, R0542's and R0543's rule scripts and grammar checkers, this release's
# tests/target, the two grammar checkers of tests/); --selftest is run with SSR_FAILFAST=1 and the mutant must be KILLED by a failed case ([FAIL] line, which includes a
# disagreement with the second reader). The unmutated copy must pass first. An edit whose anchor is not found is an ERROR (exit 2), never a pass. A mutant whose copy
# crashes is CRASHED and fails the run (a crash proves nothing about the rule). Synthetic captures only; no board capture exists.
# Usage: bash mutate_scroll_reading.sh      exit 0 iff the identity passes and every mutant is killed
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
export SM_ROOT="${ROOT}"
exec python3 -I - <<'PY'
import os, shutil, subprocess, sys, tempfile, atexit
ROOT = os.environ["SM_ROOT"]
W = tempfile.mkdtemp(prefix="r0551_smut.")
atexit.register(lambda: shutil.rmtree(W, ignore_errors=True))
FILES = ["tests/check_cores_log_grammar.sh", "tests/check_flip_log_grammar.sh"]
DIRS = ["releases/R0539_SMP_Flip/tests/host", "releases/R0542_Denise_Core1_Board/tests/host", "releases/R0543_Cores_Default_Flip/tests/host",
        "releases/R0551_Scroll_Delayed_Load/tests/target"]
S = "releases/R0551_Scroll_Delayed_Load/tests/target/scroll_sitting_reading.py"
def fresh():
    t = os.path.join(W, "t"); shutil.rmtree(t, ignore_errors=True)
    for f in FILES:
        os.makedirs(os.path.dirname(os.path.join(t, f)), exist_ok=True); shutil.copy(os.path.join(ROOT, f), os.path.join(t, f))
    for d in DIRS:
        shutil.copytree(os.path.join(ROOT, d), os.path.join(t, d), ignore=shutil.ignore_patterns("declared", "*.c", "*.h"))
    return t
def run(t):
    e = dict(os.environ); e["SSR_FAILFAST"] = "1"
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
    ("rows 1 and 2 reordered", swap(1, 2)), ("rows 2 and 3 reordered", swap(2, 3)), ("rows 3 and 4 reordered", swap(3, 4)),
    ("rows 4 and 5 reordered", swap(4, 5)), ("rows 5 and 6 reordered", swap(5, 6)), ("rows 6 and 7 reordered", swap(6, 7)),
    ("the ratio bar 100 moved to 99", rep("RATIO_MIN = 100", "RATIO_MIN = 99")),
    ("the warm-up t=30 moved to 35", rep("WARM = 30", "WARM = 35")),
    ("the warm-up t=30 moved to 25", rep("WARM = 30", "WARM = 25")),
    ("the ratio bar read at t=30 too (>= WARM)", rep("if any(t > WARM and r43.fld", "if any(t >= WARM and r43.fld")),
    ("the Oracle's field floor 3,000 moved to 3,001", rep("MIN_FIELDS = 3000 ", "MIN_FIELDS = 3001 ")),
    ("the Oracle's field floor 3,000 moved to 2,999", rep("MIN_FIELDS = 3000 ", "MIN_FIELDS = 2999 ")),
    ("R4's range end 4,689 moved to 4,688", rep("RANGE_END = 4689 ", "RANGE_END = 4688 ")),
    ("R4's range end 4,689 moved to 4,690", rep("RANGE_END = 4689 ", "RANGE_END = 4690 ")),
    ("R4's range not checked (every R4 range reads)", rep("if num == 4 and n <= RANGE_END:", "if False:")),
    ("the not-compared [BF] allowance 2 moved to 3", rep("MAX_U = 2", "MAX_U = 3")),
    ("the not-compared [BF] allowance 2 moved to 1", rep("MAX_U = 2", "MAX_U = 1")),
    ("[BF] with no line equal accepted", rep("if k < 1 or u > MAX_U:", "if u > MAX_U:")),
    ("the cut-tail set-aside removed from the grammar output", rep("if not (qm and note and note.group(1) and qm.group(1).startswith(note.group(1))):", "if True:")),
    ("the cut-tail set-aside accepts any [BF] line", rep("if not (qm and note and note.group(1) and qm.group(1).startswith(note.group(1))):", "if not qm:")),
    ("R5's [BH] floor 3,100 moved to 3,099", rep('BH_MIN = {4: 4700, 5: 3100}', 'BH_MIN = {4: 4700, 5: 3099}')),
    ("R5's [BH] floor 3,100 moved to 3,101", rep('BH_MIN = {4: 4700, 5: 3100}', 'BH_MIN = {4: 4700, 5: 3101}')),
    ("R4's stop t=205 moved to 200", rep("done = tmax >= 205 if num == 4", "done = tmax >= 200 if num == 4")),
    ("R4's stop t=205 moved to 210", rep("done = tmax >= 205 if num == 4", "done = tmax >= 210 if num == 4")),
    ("a comparison EXIT 3 (damaged) read past", rep("    if ex != 0:\n        return \"FAIL\", \"comparison EXIT %d\" % ex", "    if ex not in (0, 3):\n        return \"FAIL\", \"comparison EXIT %d\" % ex")),
    ("a missing EXIT line not a FAIL", rep('    if not m:\n        return "FAIL", "no EXIT line (the tool writes it; a hand-made line is not read)"\n    ex = int(m.group(1))', '    ex = int(m.group(1)) if m else 0')),
    ("a NOT READ outranks a FAIL", rep('"FAIL" if "FAIL" in f["oracle"].values() else "NOT READ"', '"NOT READ" if "NOT READ" in f["oracle"].values() else "FAIL"')),
    ("R5 left out of the Oracle row", rep("    for n in (4, 5):\n        if facts[n] is not None and not [c for c in inv", "    for n in (4,):\n        if facts[n] is not None and not [c for c in inv")),
    ("the exporter's id not compared", rep("if not mi or mi.group(1) != o[\"id\"]:", "if not mi:")),
    ("smp-cores=on not required on H", rep('if "smp-cores=on" not in toks:', "if False:")),
    ("more than one banner on H not invalid", rep("if len(banners) != 1:", "if len(banners) < 1:")),
    ("an H research token not invalid", rep('            if [t for t in toks if t in RESEARCH or t.startswith("cores-depth=")]:\n                inv.append(tag + ":research")', "            pass")),
    ("an F research token not invalid", rep('        if cap["cores_block"] or [t for t in cap["toks"] if t in RESEARCH or t.startswith("cores-depth=")]:\n            inv.append(tag + ":research")', "        pass")),
    ("flip-core/flip-cut not required on F", rep('if not ("flip-core=on" in cap["toks"] and "flip-cut=on" in cap["toks"]):', "if False:")),
    ("a wrong diskette not invalid", rep('    if r43.title_of(cap["disk"]) != title:\n        inv.append(tag + ":disk")', '    if False:\n        inv.append(tag + ":disk")')),
    ("a wrong image name not invalid", rep('    if cap["name"] != want:\n        inv.append(tag + ":name")', '    if False:\n        inv.append(tag + ":name")')),
    ("an early F capture not invalid", rep('        if not st or tmax < stop:', '        if not st:')),
    ("a repeat invalid again not a STOP", rep('if i and ("R%d" % n) in o["repeated"]:', 'if i and False:')),
    ("the worst tearing read as the best", rep("key=TEAR.index)", "key=lambda w: -TEAR.index(w))")),
    ("a missing statement key not row 2", rep('lambda f: f["nost"] or bool(f["missing"])', 'lambda f: f["nost"]')),
    ("capricorn_dash: there read as PARTIAL", rep('"FAIL" if f["st"].get("capricorn_dash") == "there" else "PARTIAL"', '"PARTIAL"')),
    ("capricorn_dash: changed read as PASS (not deciding)", rep('f["st"].get("capricorn_dash") in ("there", "changed")', 'f["st"].get("capricorn_dash") in ("there",)')),
    ("capricorn_dash: there not deciding", rep('f["st"].get("capricorn_dash") in ("there", "changed")', 'f["st"].get("capricorn_dash") in ("changed",)')),
    ("picture_sound_usual ignored", rep('f["st"].get("picture_sound_usual") == "no" or ', "")),
    ("capricorn_otherwise_as_usual ignored", rep(' or f["st"].get("capricorn_otherwise_as_usual") == "no"', "")),
    ("sota_as_usual ignored", rep(' or f["st"].get("sota_as_usual") == "no"', "")),
    ("wb13_as_usual ignored", rep('\n     or f["st"].get("wb13_as_usual") == "no"', "\n    ")),
    ("stutter_or_flashing_seen ignored", rep(' or f["st"].get("stutter_or_flashing_seen") == "yes"', "")),
    ("firmware_same ignored", rep(' or f["st"].get("firmware_same") == "no"', "")),
    ("lag_noticed ignored at row 7", rep('"PASS, REOPENED" if f["st"].get("lag_noticed") == "yes" else "PASS"', '"PASS"')),
    ("lag_noticed: yes read as a STOP", rep('"PASS, REOPENED" if f["st"].get("lag_noticed") == "yes" else "PASS"', '"STOP" if f["st"].get("lag_noticed") == "yes" else "PASS"')),
    ("throttled not hard", rep('hard.append(tag + ":throttled")', 'pass')),
    ("flip: refused not hard", rep('hard.append(tag + ":refused")', 'pass')),
    ("flip: torn not hard", rep('hard.append(tag + ":torn")', 'pass')),
    ("a WARNING not hard", rep('        hard.append(tag + ":warning")', '        pass')),
    ("a FATAL not hard", rep('        hard.append(tag + ":fatal")', '        pass')),
    ("a status line missing the ratio not invalid", rep('STATUS_FIELDS = ("throttled", "ratio")', 'STATUS_FIELDS = ("throttled",)')),
]
for k in ("fmis", "fskip", "late", "early", "mix", "fancbad", "fstall"):
    MUT.append(("%s dropped from the last-line zero counters" % k, rep('BLOCK_ZERO = ("fmis", "fskip", "late", "early", "mix", "fancbad", "fstall")',
        'BLOCK_ZERO = (%s,)' % ", ".join('"%s"' % x for x in ("fmis", "fskip", "late", "early", "mix", "fancbad", "fstall") if x != k))))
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
    clean = msg.startswith("[FAIL]")
    print("  [%s] mutant '%s' %s" % ("PASS" if (rc != 0 and clean) else "FAIL", name, ("KILLED: " + msg[:150]) if (rc != 0 and clean) else ("CRASHED, not a case kill: " + msg[:150]) if rc != 0 else "SURVIVED"))
    bad = bad or rc == 0 or not clean
print("mutate_scroll_reading: %d mutants, %s" % (len(MUT), "every one killed" if not bad else "FAILURES above"))
sys.exit(1 if bad else 0)
PY
