#!/usr/bin/env bash
#
# R0538 (specs/go_no_go_computation.md section 7) - THE 26 MUTANTS of tests/host/go_no_go.py (M01-M26). `go_no_go.py --selftest` must FAIL on each,
# and on the self-test the specification names. R0537's pattern: a scratch copy, one change, run, require a non-zero exit and record which
# self-tests failed, discard.
#
#   The unmutated copy must pass FIRST. An edit whose anchor is not found exactly once is an ERROR of the runner (exit 2), never a pass.
#   The scratch copy keeps the tool's relative position to R0537's harness (a symlink to the real R0537 release folder), so the hash check
#   of the harness is real in every run. The repository is never modified; the scratch directory is deleted on exit.
#   Multi-site mutants, stated: M05 changes both conditions (the old Q4 form: delta on the second only).
#
# Usage: bash mutate_go_no_go.sh [repo-root] [id ...]
set -u
ROOT="$(cd "${1:-$(dirname "${BASH_SOURCE[0]}")/../../../..}" && pwd)"
shift || true
export GM_ROOT="${ROOT}"
export GM_ONLY="$*"
exec python3 -I -B - <<'PYEOF'
import atexit, os, re, shutil, subprocess, sys, tempfile

ROOT = os.environ["GM_ROOT"]
ONLY = set(os.environ.get("GM_ONLY", "").split())
SRC = os.path.join(ROOT, "releases", "R0538_Go_No_Go", "tests", "host", "go_no_go.py")
W = tempfile.mkdtemp(prefix="r0538_mut.")
atexit.register(lambda: shutil.rmtree(W, ignore_errors=True))
os.makedirs(os.path.join(W, "releases", "R0538_Go_No_Go", "tests", "host"))
os.symlink(os.path.join(ROOT, "releases", "R0537_Line_Profile"), os.path.join(W, "releases", "R0537_Line_Profile"))
DST = os.path.join(W, "releases", "R0538_Go_No_Go", "tests", "host", "go_no_go.py")
orig = open(SRC).read()

# (id, what, [(old, new), ...], the self-test(s) the specification names)
M = [
    ("M01", ">= to > on the first condition", [("first = x >= bar", "first = x > bar")], "ST1 ST6"),
    ("M02", "> to >= on the second condition", [("second = x > 1.0", "second = x >= 1.0")], "ST1"),
    ("M03", "delta removed from the first condition", [("first = x >= bar", "first = G >= bar")], "ST7 ST6"),
    ("M04", "delta removed from the second condition", [("second = x > 1.0", "second = G > 1.0")], "ST5"),
    ("M05", "delta on the second only (the old Q4 form)", [("first = x >= bar", "first = G >= bar"), ("second = x > 1.0", "second = G > 1.0 + delta")], "ST7"),
    ("M06", "linear sum to quadrature", [("delta = stat + comp[8]", "delta = quad + comp[8]")], "ST10 (the combination; ST3 cannot: one component)"),
    ("M07", "component 8 dropped", [("delta = stat + comp[8]", "delta = stat")], "ST3"),
    ("M08", "c3 with the sample sd", [("statistics.pstdev(", "statistics.stdev(")], "ST10"),
    ("M09", "c1 over one boot's windows instead of the matched pair", [('if r["bi"] == 1}', 'if r["bi"] == 0}')], "ST10 ST11"),
    ("M10", "x p50 for max", [('def evaluate(ctx, H):\n    S, T = H["S"], H["T"][4, "max"]', 'def evaluate(ctx, H):\n    S, T = H["S"], H["T"][4, "p50"]')], "ST10"),
    ("M11", "g1 for g4", [('def evaluate(ctx, H):\n    S, T = H["S"], H["T"][4, "max"]', 'def evaluate(ctx, H):\n    S, T = H["S"], H["T"][1, "max"]')], "ST10"),
    ("M12", "selector by G margin", [('Hc = min(recs, key=lambda r: (r["mc"], r["t"], r["gi"]))', 'Hc = min(recs, key=lambda r: (r["mg"], r["t"], r["gi"]))')], "ST9"),
    ("M13", "validity predicate weakened (t >= 5)", [('w["t"] >= 30 and w["fields"]', 'w["t"] >= 5 and w["fields"]')], "ST8"),
    ("M14", "late == fields dropped", [(' and w["late"] == w["fields"] and w["thr"]', ' and w["thr"]')], "ST8"),
    ("M15", "96,450 altered", [("BAR_CYC = 96450.0 ", "BAR_CYC = 96451.0 ")], "ST3 ST4 ST6"),
    ("M16", "S without kappa", [('                r["Cp"], r["Xb"] = Cp, Xb\n', '                r["Cp"], r["Xb"] = Cp, Xb\n                r["S"] = r["cplw"]\n                r["G"] = {k: r["cplw"] / v for k, v in r["T"].items()}\n')], "ST3"),
    ("M17", "hash check removed", [("        if got != sha:\n            raise Stop(3, \"HASH MISMATCH: %s is %s, expected %s\" % (name, got, sha))", "        if False:\n            raise Stop(3, \"HASH MISMATCH: %s is %s, expected %s\" % (name, got, sha))")], "ST12"),
    ("M18", "exit status of a NO-GO changed to 1", [("    code = 0                                               # a GO is never a green exit and a NO-GO is not an error", '    code = 0 if ev["verdict"] == "GO" else 1')], "ST4"),
    ("M19", "INCONCLUSIVE comparison < to <=", [("return abs(G - bar) < delta", "return abs(G - bar) <= delta")], "ST7"),
    ("M20", "INCONCLUSIVE threshold delta_stat instead of delta", [('flag=within(G, cm["delta"], bar)', 'flag=within(G, cm["stat"], bar)')], "ST7"),
    ("M21", "component 2 (A/A) dropped", [("comp[2] = worst[0]", "comp[2] = 0.0")], "ST10"),
    ("M22", "component 4 (x_d choice) dropped", [('comp[4] = abs(H["G"][4, "p50"] - H["G"][4, "max"])', "comp[4] = 0.0")], "ST10"),
    ("M23", "component 5 (cal) dropped", [("comp[5] = dG(srange * spans)", "comp[5] = 0.0")], "ST10"),
    ("M24", "component 6 (closure residual) dropped", [('comp[6] = dG(ctx["eps"])', "comp[6] = 0.0")], "ST10"),
    ("M25", "component 7 (grain) dropped", [("comp[7] = dG(GRAIN_BIN + L.TICK_CYC)", "comp[7] = 0.0")], "ST3"),
    ("M26", "the as-received line computed with the Q1 rule", [("    return G >= bar and G > 1.0 + delta", '    return decide(G, delta, bar)["verdict"] == "GO"')], "ST7"),
]


def run():
    r = subprocess.run([sys.executable, "-I", "-B", DST, "--selftest"], capture_output=True, text=True)
    failed = re.findall(r"^(ST\d+) FAIL", r.stdout, re.M)
    return r.returncode, failed, (r.stdout + r.stderr)


open(DST, "w").write(orig)
rc, failed, out = run()
if rc != 0:
    print("ERROR: the unmutated copy does not pass its own self-test (exit %d):\n%s" % (rc, out))
    sys.exit(2)
print("unmutated copy: self-test passes (exit 0)")
survived, errors, killed = [], 0, 0
for mid, what, edits, named in M:
    if ONLY and mid not in ONLY:
        continue
    txt = orig
    for old, new in edits:
        if txt.count(old) != 1:
            print("ERROR %s: anchor found %d times (want 1): %r" % (mid, txt.count(old), old[:70]))
            errors += 1
            break
        txt = txt.replace(old, new)
    else:
        open(DST, "w").write(txt)
        rc, failed, out = run()
        if rc != 0 and failed:
            killed += 1
            print("%s killed by %-18s (spec names: %-48s) %s" % (mid, " ".join(failed), named, what))
        elif rc != 0:
            killed += 1
            print("%s killed (exit %d, no ST line: crash or Stop) (spec names: %s) %s\n    %s" % (mid, rc, named, what, out.strip().splitlines()[-1] if out.strip() else ""))
        else:
            survived.append(mid)
            print("%s SURVIVED  %s" % (mid, what))
print("mutants run: %d, killed %d, survived %d, runner errors %d" % (killed + len(survived) + errors, killed, len(survived), errors))
sys.exit(2 if errors else (1 if survived else 0))
PYEOF
