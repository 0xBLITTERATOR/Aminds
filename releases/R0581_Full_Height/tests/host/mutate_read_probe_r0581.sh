#!/usr/bin/env bash
#
# mutate_read_probe_r0581.sh - R0581 Gate 0 (probe_spec.txt 6): THE READER'S MUTANTS. Each mutant is ONE edit of tests/target/read_probe_r0581.py in a
# SCRATCH copy (the repository's file is never edited); inject_probe_r0581.py is run on the copy (--reader) and the mutant must be KILLED (a case read
# otherwise than declared, a crash). The unmutated copy must pass first. An anchor not found exactly once is an ERROR (exit 2), never a pass.
# R0580's mutate_read_s1_r0580.sh shape. Model in force: Opus 5.5.
# Usage: bash mutate_read_probe_r0581.sh      exit 0 iff the identity passes and every mutant is killed
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export MR_HERE="${HERE}"
exec python3 -I -B - <<'PY'
import os, shutil, subprocess, sys, tempfile
HERE = os.environ["MR_HERE"]
SRC = os.path.join(HERE, "..", "target", "read_probe_r0581.py")
INJ = os.path.join(HERE, "inject_probe_r0581.py")
W = tempfile.mkdtemp(prefix="r0581_pmut.", dir=os.environ.get("TMPDIR"))
M = [
    ("P1", "the five-buffer threshold moved (5 -> 4)", [("NEED = 5 ", "NEED = 4 ")]),
    ("P2", "the frame height taken as today's (572 -> 512)", [("H = 572 ", "H = 512 ")]),
    ("P3", "FOUR folded into FEWER", [("    if n == FOUR:\n", "    if False:\n")]),
    ("P4", "the echo test dropped", [("if e.get(j * H) != j * H]", "if False]")]),
    ("P5", "a refusal read as a bad grant", [('    if r["init"] == 2:\n        return "REFUSED"', '    if r["init"] == 2:\n        return "BAD-GRANT"')]),
    ("P6", "the geometry check dropped", [('    if (r["rw"], r["rh"]) != (W, H):\n', '    if False:\n')]),
    ("P7", "a missing end not read as INCOMPLETE", [('    if not p["end"]:\n        last', '    if False:\n        last')]),
    ("P8", "the banner's image name not checked", [('    if name != IMAGE[which] or "fb-probe=on" not in cfg.split():', '    if "fb-probe=on" not in cfg.split():')]),
    ("P9", "fb-probe=on not checked", [('    if name != IMAGE[which] or "fb-probe=on" not in cfg.split():', '    if name != IMAGE[which]:')]),
    ("P10", "probe B's value moved (1500 -> 1400)", [("B_VALUE = 1500 ", "B_VALUE = 1400 ")]),
    ("P11", "COMPARE: an equal cap read as moved", [('        elif rb["rv"] > ra["rv"]:\n', '        elif rb["rv"] >= ra["rv"]:\n')]),
    ("P12", "the spec's table not checked", [('        if (r["label"], r["w"], r["h"], r["virt"]) != (lab, w, h, v):\n', '        if False:\n')]),
    ("P13", "the control P6 compared with another cap (2560 -> 2048)", [("TODAY_CAP = 2560 ", "TODAY_CAP = 2048 ")]),
    ("P14", "P7's order check dropped", [('(r1["init"], r1["rv"]) != (r7["init"], r7["rv"])', 'False')]),
    ("P15", "the exit code of the FIRST log, not the last", [("        code = CODES[cls]\n", "        code = CODES[cls] if which == \"a\" else code\n")]),
    ("P16", "noise not told from silence", [('" (noise: the baud rate or the wiring)" if p["nontext"] else ""', '""')]),
    ("P17", "the banner-less capture attributed anyway", [('    if p["banner"] is None:\n        return p, "WRONG-IMAGE"', '    if False:\n        return p, "WRONG-IMAGE"')]),
    ("P18", "STOPPED-BEFORE read as INCOMPLETE", [('        return p, "STOPPED-BEFORE"', '        return p, "INCOMPLETE"')]),
    ("P19", "a missing echo line not caught", [('if r["init"] == 0 and r["rh"] != 0 and k not in p["echo"]', 'if False')]),
    ("P20", "a readback of 0 not named", [('" (a readback of 0)" if r["rv"] == 0 else ""', '""')]),
    ("P21", "NEXT for FOUR says B is not needed", [('          "FOUR": "boot B', '          "FOUR": "B is not needed; boot B')]),
    ("P22", "the rule's fingerprint not recognised", [('"the rule\'s fingerprint, 2 x max_framebuffer_height = %d" % B_RULE if r1["rv"] == B_RULE', '"x" if False')]),
]
def run(path):
    r = subprocess.run([sys.executable, "-I", "-B", INJ, "--reader", path, "--quiet"], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    return r.returncode, r.stdout.decode("latin-1").strip().split("\n")[-1]
base = os.path.join(W, "read_probe_r0581.py")
shutil.copy(SRC, base)
rc, last = run(base)
if rc != 0:
    print("IDENTITY: FAIL - the unmutated reader does not pass: " + last); sys.exit(1)
print("IDENTITY: PASS (" + last + ")")
src = open(SRC).read()
err = 0; survived = 0
for tag, what, edits in M:
    t = src
    bad = False
    for a, b in edits:
        if t.count(a) != 1:
            print("ERROR %s: anchor found %d times: %r" % (tag, t.count(a), a[:60])); bad = True; break
        t = t.replace(a, b)
    if bad:
        err += 1; continue
    p = os.path.join(W, "m_%s.py" % tag)
    open(p, "w").write(t)
    rc, last = run(p)
    if rc == 0:
        survived += 1
        print("SURVIVED %s: %s" % (tag, what))
    else:
        print("KILLED %s: %s (%s)" % (tag, what, last))
shutil.rmtree(W)
print("MUTANTS: %d, killed %d, survived %d, anchor errors %d" % (len(M), len(M) - survived - err, survived, err))
sys.exit(2 if err else (1 if survived else 0))
PY
