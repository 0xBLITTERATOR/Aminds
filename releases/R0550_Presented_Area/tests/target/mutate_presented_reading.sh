#!/usr/bin/env bash
#
# mutate_presented_reading.sh - R0550 (specs/presented_area.md section 8): THE MUTANTS of the presented-area sitting's rule script
# (presented_area_reading.py, the first reader). Each mutant is one edit of the script in a SCRATCH COPY of the files it reads (R0542's, R0543's and R0539's
# rule scripts and grammar checkers, this release's tests/target, the two grammar checkers of tests/); --selftest is run with PAR_FAILFAST=1 and the mutant must
# be KILLED by a failed case ([FAIL] line, which includes a disagreement with the second reader). The unmutated copy must pass first. An edit whose anchor is not
# found is an ERROR (exit 2), never a pass. A mutant whose copy crashes is CRASHED and fails the run (a crash proves nothing about the rule). Rows 3 and 4 have
# disjoint predicates in every reachable state (without a statement the tearing is read as 'gone'), so exchanging them changes no outcome: that mutant is caught
# by the structural case (the rows in order), said on its line.
# Usage: bash mutate_presented_reading.sh      exit 0 iff the identity passes and every mutant is killed
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
export PM_ROOT="${ROOT}"
exec python3 -I - <<'PY'
import os, shutil, subprocess, sys, tempfile, atexit
ROOT = os.environ["PM_ROOT"]
W = tempfile.mkdtemp(prefix="r0550_pmut.")
atexit.register(lambda: shutil.rmtree(W, ignore_errors=True))
FILES = ["tests/check_cores_log_grammar.sh", "tests/check_flip_log_grammar.sh"]
DIRS = ["releases/R0539_SMP_Flip/tests/host", "releases/R0542_Denise_Core1_Board/tests/host", "releases/R0543_Cores_Default_Flip/tests/host",
        "releases/R0550_Presented_Area/tests/target"]
S = "releases/R0550_Presented_Area/tests/target/presented_area_reading.py"
def fresh():
    t = os.path.join(W, "t"); shutil.rmtree(t, ignore_errors=True)
    for f in FILES:
        os.makedirs(os.path.dirname(os.path.join(t, f)), exist_ok=True); shutil.copy(os.path.join(ROOT, f), os.path.join(t, f))
    for d in DIRS:
        shutil.copytree(os.path.join(ROOT, d), os.path.join(t, d), ignore=shutil.ignore_patterns("declared", "*.c", "*.h"))
    return t
def run(t):
    e = dict(os.environ); e["PAR_FAILFAST"] = "1"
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
    ("rows 1 and 2 reordered", swap(1, 2)), ("rows 2 and 3 reordered", swap(2, 3)), ("rows 3 and 4 reordered (disjoint predicates: the structural case)", swap(3, 4)),
    ("rows 4 and 5 reordered", swap(4, 5)), ("rows 5 and 6 reordered", swap(5, 6)), ("rows 6 and 7 reordered", swap(6, 7)), ("rows 7 and 8 reordered", swap(7, 8)),
    ("the validity floor of keyboard windows 8 moved to 7", rep("KBD_TO, KBD_MIN_WINDOWS = 20, 170, 8", "KBD_TO, KBD_MIN_WINDOWS = 20, 170, 7")),
    ("the validity floor of keyboard windows 8 moved to 9", rep("KBD_TO, KBD_MIN_WINDOWS = 20, 170, 8", "KBD_TO, KBD_MIN_WINDOWS = 20, 170, 9")),
    ("the ratio bar 100 moved to 99", rep("RATIO_MIN = 100", "RATIO_MIN = 99")),
    ("the warm-up t=30 moved to 35", rep("WARM = 30", "WARM = 35")),
    ("the warm-up t=30 moved to 25", rep("WARM = 30", "WARM = 25")),
    ("the ratio bar read at t=30 too (>= WARM)", rep("if any(t > WARM and (r43.num(l", "if any(t >= WARM and (r43.num(l")),
    ("the worst tearing read as the best", rep("key=TEAR.index)", "key=lambda w: -TEAR.index(w))")),
    ("P4 and P5 swapped in the keyboard comparison", rep("kbd = kbd_verdict(facts[4], facts[5], p_name)", "kbd = kbd_verdict(facts[5], facts[4], p_name)")),
    ("the attribution always names R0550", rep('return "stop-r0550" if f4["name"] == "r0550-bench-p" else "stop-image"', 'return "stop-r0550"')),
    ("in_refused dropped from the loss counters", rep('LOSS = ("uart_rx_overruns", "kbd_seq_gaps", "kbd_bad_sync", "kbd_bad_frame", "in_refused")', 'LOSS = ("uart_rx_overruns", "kbd_seq_gaps", "kbd_bad_sync", "kbd_bad_frame")')),
    ("PARTIAL on >= instead of > (equal loss)", rep("if any(a[k] > b[k] for k in LOSS):", "if any(a[k] >= b[k] for k in LOSS):")),
    ("right_strip: obvious ignored", rep(' or f["st"].get("right_strip") == "obvious"', "")),
    ("capricorn_p_whole ignored", rep('f["st"].get("capricorn_p_whole") == "no" or ', "")),
    ("lag_noticed ignored at row 8", rep('"PASS, REOPENED" if f["st"].get("lag_noticed") == "yes" else "PASS"', '"PASS"')),
    ("firmware_same ignored", rep(' or f["st"].get("firmware_same") == "no"', "")),
    ("stutter_or_flashing_seen ignored", rep(' or f["st"].get("stutter_or_flashing_seen") == "yes"', "")),
    ("a repeat invalid again not a STOP", rep('if i and ("P%d" % n) in repeated:', 'if i and False:')),
    ("fstall not hard", rep('for k in ("fstall", "fmis", "mix"):', 'for k in ("fmis", "mix"):')),
    ("mix not hard", rep('for k in ("fstall", "fmis", "mix"):', 'for k in ("fstall", "fmis"):')),
    ("throttled read on P1-P4 (not P1-P3 only)", rep("    if num <= 3:\n        for t, l in st:\n            thr", "    if num <= 4:\n        for t, l in st:\n            thr")),
    ("n other than 5 not NOT WIDENED", rep('or facts[n]["n"] != 5)', ')')),
    ("the standard-window-only boot line not NOT WIDENED", rep('or facts[n]["boot"][2] or facts[n]["n"]', 'or facts[n]["n"]')),
    ("a missing boot line not invalid", rep('            inv.append(tag + ":noboot")', '            pass')),
    ("a missing statement key not row 3", rep('lambda f: f["nost"] or bool(f["missing"])', 'lambda f: f["nost"]')),
    ("B1: indistinct accepted without the Workbench bands", rep('or (f["st"].get("sota_more_border") == "indistinct" and f["st"].get("wb13_border_bands") != "yes")', 'or False')),
    ("B1: indistinct read as no", rep('or (f["st"].get("sota_more_border") == "indistinct" and f["st"].get("wb13_border_bands") != "yes")', 'or f["st"].get("sota_more_border") == "indistinct"')),
    ("B1: wb13_border_bands words not checked", rep('OPTIONAL = {"wb13_border_bands": YN}', 'OPTIONAL = {}')),
    ("K1: the margin 11/10 moved to 10/10 (any rise counts)", rep("KBD_MARGIN_NUM, KBD_MARGIN_DEN = 11, 10", "KBD_MARGIN_NUM, KBD_MARGIN_DEN = 10, 10")),
    ("K1: the margin 11/10 moved to 12/10", rep("KBD_MARGIN_NUM, KBD_MARGIN_DEN = 11, 10", "KBD_MARGIN_NUM, KBD_MARGIN_DEN = 12, 10")),
    ("K1: the strict test made >=", rep("and KBD_MARGIN_DEN * (pk[t] - pk[t - 5]) > KBD_MARGIN_NUM * top)", "and KBD_MARGIN_DEN * (pk[t] - pk[t - 5]) >= KBD_MARGIN_NUM * top)")),
    ("K1: the loss read on the last line, not as a rise from t=20", rep('f["loss"] = {k: (r43.num(l1, k) or 0) - (r43.num(l0 or "", k) or 0) for k in LOSS}', 'f["loss"] = {k: (r43.num(st[-1][1], k) or 0) for k in LOSS}')),
    ("K1: the loss window ends at the last line, not at t=170", rep("endt = max((t for t in lines if t <= KBD_TO), default=None)", "endt = max((t for t in lines), default=None)")),
    ("K1: the validity reads kbd_present again", rep('        f["kbd_windows"] = wins\n', '        f["kbd_windows"] = wins\n        if any(r43.fld(l, "kbd_present") != "true" for _, l in st):\n            inv.append(tag + ":kbdvalid")\n')),
    # K1 made 'the keyboard windows counted from t=5' an EQUIVALENT mutant: the windows ending at 10..20 are the rest windows, which cannot exceed 11/10 of
    # their own highest, and the window ending at t=5 has no line before it. It is replaced by the mutant that moves the rest windows into the movement.
    ("K1: the rest windows moved to end at 15, 20, 25", rep("KBD_REST_ENDS = (10, 15, 20)", "KBD_REST_ENDS = (15, 20, 25)")),
    ("a wrong diskette not invalid", rep('    if r43.title_of(cap["disk"]) != title:\n        inv.append(tag + ":disk")', '    if False:\n        inv.append(tag + ":disk")')),
    ("an early capture not invalid", rep('    if not st or max(t for t, _ in st) < stop:', '    if not st:')),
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
    clean = msg.startswith("[FAIL]")
    print("  [%s] mutant '%s' %s" % ("PASS" if (rc != 0 and clean) else "FAIL", name, ("KILLED: " + msg[:150]) if (rc != 0 and clean) else ("CRASHED, not a case kill: " + msg[:150]) if rc != 0 else "SURVIVED"))
    bad = bad or rc == 0 or not clean
print("mutate_presented_reading: %d mutants, %s" % (len(MUT), "every one killed" if not bad else "FAILURES above"))
sys.exit(1 if bad else 0)
PY
