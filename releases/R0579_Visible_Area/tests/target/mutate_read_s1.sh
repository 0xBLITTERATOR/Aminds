#!/usr/bin/env bash
#
# mutate_read_s1.sh - R0579 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; specs/visible_area.txt 7.5, the reader's mutants): each mutant is ONE
# edit of a reader in a SCRATCH copy (read_s1.py or read_s1b.py; the repository's files are never edited); inject_s1.py is run on the copy (--readers) and the mutant must be
# KILLED - a case read otherwise than declared, a disagreement between the two readers, a crash, or the structural check. The unmutated copy must pass first. An anchor not
# found exactly once is an ERROR (exit 2), never a pass. Model in force: Opus 5.5.
# Usage: bash mutate_read_s1.sh      exit 0 iff the identity passes and every mutant is killed
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export MR_HERE="${HERE}"
exec python3 -I -B - <<'PY'
import os, shutil, subprocess, sys, tempfile
HERE = os.environ["MR_HERE"]
W = tempfile.mkdtemp(prefix="r0579_rmut.", dir=os.environ.get("TMPDIR"))
A, B = "read_s1.py", "read_s1b.py"
M = [
    ("R1", "the rule-L threshold moved (-5,000 -> -5,001)", A, [("LEAD_MIN = -5000 ", "LEAD_MIN = -5001 ")]),
    ("R1b", "read_s1b: the threshold moved (-5,000 -> -5,001)", B, [("FLOOR_US = -5000\n", "FLOOR_US = -5001\n")]),
    ("R2", "n 5 -> 4", A, [("N_BUF = 5 ", "N_BUF = 4 ")]),
    ("R2b", "read_s1b: n 5 -> 4", B, [("BUFFERS = 5\n", "BUFFERS = 4\n")]),
    ("R3", "the row order swapped: the grant's 4d read after rule L", A,
     [('        if n != N_BUF:\n            return o, result(o, "STOP", "WIDE-BUT-N4", n=n, width=width)\n', "        pass\n"),
      ("    # row 6\n", '    if form == "WIDE" and n != N_BUF:\n        return o, result(o, "STOP", "WIDE-BUT-N4", n=n, width=width)\n    # row 6\n')]),
    ("R4", "a key ignored (sota_left_frame_whole)", A, [('                          ("sota_left_frame_whole", "no", "SOTA-LEFT")):', "                          ):")]),
    ("R4b", "read_s1b: a key ignored (firmware_same)", B, [('    if got["firmware_same"] == "no":\n', '    if False:\n')]),
    ("R5", "the leg's 125 s changed (-> 120)", A, [("LEG_LAST = 125 ", "LEG_LAST = 120 ")]),
    ("R5b", "read_s1b: the leg's 125 s changed (-> 120)", B, [("LEG_THROUGH = 125\n", "LEG_THROUGH = 120\n")]),
    ("R6", "the first menu line taken as the last", A, [("    menu = next((i for i, l in enumerate(L) if l.startswith(MENU_OPEN)), len(L))\n",
                                                       "    menu = max([i for i, l in enumerate(L) if l.startswith(MENU_OPEN)] or [len(L)])\n")]),
    ("R6b", "read_s1b: the first menu line taken as the last", B, [('        if l.startswith("[R0564] menu opened") and f["menu"] is None:\n', '        if l.startswith("[R0564] menu opened"):\n')]),
    ("R7", "the grammar loosened to the prefix", A, [('G_WIDE = (r"784 x 512 \\(periods 186', 'G_WIDE = (r".*?" + G_GRANT if True else (r"784 x 512 \\(periods 186')]),
    ("R7b", "read_s1b: the grammar loosened to the prefix (the WIDE text not checked)", B, [("    r = eat(s, WIDE_TEXT)\n", "    r = s[s.index('granted width='):] if 'granted width=' in s else None\n")]),
    ("R8", "the granted width ignored (4b read as 4)", A, [("        if width > C_W:\n", "        if False:\n")]),
    ("R8b", "read_s1b: the granted width ignored", B, [('        if g["width"] > WIDTH_WANTED:\n', "        if False:\n")]),
    ("R9", "the two readers sharing a function (read_s1b takes read_s1's boot parser)", B, [("import sys\n", "import sys\nfrom read_s1 import parse_boot as _pb\n")]),
    ("R10", "the NOT ATTRIBUTED distinction dropped (t = 120 read as plain FAIL RULE-L)", A, [("        if t <= ATTR_LAST_S:\n", "        if True:\n")]),
    ("R10b", "read_s1b: the NOT ATTRIBUTED distinction dropped", B, [("            if T > ATTRIBUTABLE_UNTIL:\n", "            if False:\n")]),
    ("R11", "the boundary moved from 55 to 125", A, [("ATTR_LAST_S = 55 ", "ATTR_LAST_S = 125 ")]),
    ("R11b", "read_s1b: the boundary moved from 55 to 125", B, [("ATTRIBUTABLE_UNTIL = 55\n", "ATTRIBUTABLE_UNTIL = 125\n")]),
    ("R12", "the first-violated-window rule reversed (the last decides)", A, [("            first_bad = (T_of[i], lead, late, r)\n            break\n", "            first_bad = (T_of[i], lead, late, r)\n")]),
    ("R12b", "read_s1b: the first-violated-window rule reversed", B, [("    for s, T in zip(leg, clock):\n", "    for s, T in reversed(list(zip(leg, clock))):\n")]),
    ("R13", "4b tested before 4d (a padded grant with n = 4 REPORTED)", A, [("        if n != N_BUF:\n", "        if n != N_BUF and width <= C_W:\n")]),
    ("R13b", "read_s1b: 4b without n", B, [("        if n != BUFFERS:\n", "        if n != BUFFERS and g[\"width\"] <= WIDTH_WANTED:\n")]),
    # D-16 (Gate 3, 2026-12-04): the swap window's ratio, listed and not judged
    ("R14", "D-16 dropped (the swap window's ratio judged: the real dip reads STOP RATIO)", A, [("        if swap and r is not None and r < 100:\n", "        if False:\n")]),
    ("R14b", "read_s1b: D-16 dropped", B, [("        if holds_load and rv is not None and digits(rv) and int(rv) < 100:\n", "        if False:\n")]),
    ("R15", "D-16 widened to every window (no load needed)", A, [("        if swap and r is not None and r < 100:\n", "        if r is not None and r < 100:\n")]),
    ("R15b", "read_s1b: D-16 widened to every window", B, [("        if holds_load and rv is not None and digits(rv) and int(rv) < 100:\n", "        if rv is not None and digits(rv) and int(rv) < 100:\n")]),
    ("R16", "D-16 excusing a missing ratio", A, [("        if swap and r is not None and r < 100:\n", "        if swap and (r is None or r < 100):\n")]),
    ("R16b", "read_s1b: D-16 excusing a missing ratio", B, [("        if holds_load and rv is not None and digits(rv) and int(rv) < 100:\n", "        if holds_load and (rv is None or not digits(rv) or int(rv) < 100):\n")]),
    # D-17 (Gate 4, 2026-12-04, his answer G4-1 a): the load first, then the reset and "inserted" in either order; a reset before the load not read; the title's
    # reset the first after the load
    ("R17", "D-17 undone: Gate 3's rule back (the reset searched after 'inserted')", A,
     [("        jr = next((i for i in range(jl + 1, hi) if L[i].startswith(REWOUND)), None)\n",
       "        jr = next((i for i in range((hi if ji is None else ji) + 1, hi) if L[i].startswith(REWOUND)), None)\n")]),
    ("R17b", "read_s1b: D-17 undone (the reset searched after 'inserted')", B,
     [('        rs = [i for i in F["resets"] if ld[0] < i < hi]\n', '        rs = [i for i in F["resets"] if (ins or [hi])[0] < i < hi]\n')]),
    ("R18", "the first reset after the REQUEST decides (a reset before the load is ORDER: finding C's other reading)", A,
     [("        jr = next((i for i in range(jl + 1, hi) if L[i].startswith(REWOUND)), None)\n",
       "        jr = next((i for i in range(lo + 1, hi) if L[i].startswith(REWOUND)), None)\n        jr = None if jr is not None and jr < jl else jr\n")]),
    ("R18b", "read_s1b: the first reset after the request decides", B,
     [('        rs = [i for i in F["resets"] if ld[0] < i < hi]\n', '        rs = [i for i in F["resets"] if lo < i < hi][:1]\n        rs = [i for i in rs if i > ld[0]]\n')]),
    ("R19", "'inserted' no longer required", A, [("        if ji is None or jr is None:\n", "        if jr is None:\n")]),
    ("R19b", "read_s1b: 'inserted' no longer required", B, [("        if not ins or not rs:\n", "        if not rs:\n")]),
    ("R20", "the title's reset taken as the LAST reset of its window", A,
     [("        rew_at.append(jr)\n", "        rew_at.append(max(i for i in range(jl + 1, hi) if L[i].startswith(REWOUND)))\n")]),
    ("R20b", "read_s1b: the title's reset taken as the last of its window", B, [("        last_reset = rs[0]\n", "        last_reset = rs[-1]\n")]),
]
def run(d):
    r = subprocess.run([sys.executable, "-I", "-B", os.path.join(HERE, "inject_s1.py"), "--readers", d, "--quiet"], capture_output=True, text=True)
    return r.returncode, (r.stdout + r.stderr).strip().split("\n")
def fresh():
    d = os.path.join(W, "r"); shutil.rmtree(d, ignore_errors=True); os.makedirs(d)
    for f in (A, B):
        shutil.copy(os.path.join(HERE, f), os.path.join(d, f))
    return d
try:
    d = fresh()
    rc, out = run(d)
    print("  [%s] M0 identity: the unmutated readers: %s" % ("PASS" if rc == 0 else "FAIL", out[-1]))
    if rc != 0:
        print("\n".join(out[-10:])); sys.exit(1)
    bad = 0
    for mid, what, f, edits in M:
        d = fresh(); p = os.path.join(d, f); t = open(p, encoding="utf-8").read()
        for old, new in edits:
            if t.count(old) != 1:
                print("  [ERROR] %s: the anchor %r is found %d times in %s" % (mid, old[:60], t.count(old), f)); sys.exit(2)
            t = t.replace(old, new)
        open(p, "w", encoding="utf-8").write(t)
        rc, out = run(d)
        why = next((l.strip() for l in out if l.strip().startswith("[FAIL]")), out[-1])
        print("  [%s] %s %s (%s): %s" % ("KILLED" if rc != 0 else "SURVIVED", mid, what, f, why[:200]))
        bad += 0 if rc != 0 else 1
    print("mutate_read_s1: %d mutants, %s" % (len(M), "every one killed" if not bad else "%d SURVIVED" % bad))
    sys.exit(1 if bad else 0)
finally:
    shutil.rmtree(W, ignore_errors=True)
PY
