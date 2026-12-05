#!/usr/bin/env bash
#
# mutate_read_s1_r0580.sh - R0580 Gate 3 (specs/right_edge.txt 9.3, the reader's own mutants; R0579's mutate_read_s1.sh shape): each mutant is ONE edit of a reader in a
# SCRATCH copy (read_s1_r0580.py or read_s1b_r0580.py; the repository's files are never edited); inject_s1_r0580.py is run on the copy (--readers) and the mutant must be
# KILLED - a case read otherwise than declared, a disagreement between the two readers, a crash, a differing constant, or the structural check. The unmutated copy must pass
# first. An anchor not found exactly once is an ERROR (exit 2), never a pass. Model in force: Opus 5.5.
# Spec 9.3's list: the NOT ATTRIBUTED distinction dropped (F and P), T_F or T_P moved by one window, the R0579-arm verdict omitted from the P cause, I-ORACLE-B30's cause
# collapsed into the generic FAIL ORACLE, a threshold moved (-5,000 to -5,001), row order swapped, a key ignored, the leg's 125 s changed, the first menu line taken as the
# last, the Oracle compared against the OLD hashes, the old/new hash sets exchanged. Each in both readers (b), plus the readings Gate 3 declared (TA-12..TA-15).
# Gate 3 round 2 (revision 5.3): Q28-Q35, the sitting S2's row 6S (from 35, to 365, hard inside T_F, the P wait 485, the P truncation 365, the ratio above 100, --s2 on
# the command line), each in both readers.
# Usage: bash mutate_read_s1_r0580.sh      exit 0 iff the identity passes and every mutant is killed
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export MR_HERE="${HERE}"
exec python3 -I -B - <<'PY'
import os, shutil, subprocess, sys, tempfile
HERE = os.environ["MR_HERE"]
W = tempfile.mkdtemp(prefix="r0580_rmut.", dir=os.environ.get("TMPDIR"))
A, B = "read_s1_r0580.py", "read_s1b_r0580.py"
M = [
    ("Q1", "the NOT ATTRIBUTED distinction dropped (F and P)", A, [("        if t <= tl:\n", "        if True:\n")]),
    ("Q1b", "read_s1b: the NOT ATTRIBUTED distinction dropped", B, [("            if s[\"t\"] > limit:\n", "            if False:\n")]),
    ("Q2", "T_F moved by one window (125 -> 130)", A, [("T_F = 125\n", "T_F = 130\n")]),
    ("Q2b", "read_s1b: T_F moved by one window (125 -> 120)", B, [("ATTRIB_F = 125\n", "ATTRIB_F = 120\n")]),
    ("Q3", "T_P moved by one window (45 -> 50)", A, [("T_P = 45\n", "T_P = 50\n")]),
    ("Q3b", "read_s1b: T_P moved by one window (45 -> 40)", B, [("ATTRIB_P = 45\n", "ATTRIB_P = 40\n")]),
    ("Q4", "the R0579-arm verdict omitted from the P cause", A, [('("structure base %s, r0579-arm %s" % (cck, cck79))', '("structure base %s" % cck)')]),
    ("Q4b", "read_s1b: the R0579-arm verdict omitted", B, [('"structure base %s, r0579-arm %s" % (cck, cck79)', '"structure base %s" % (cck,)')]),
    ("Q5", "I-ORACLE-B30's cause collapsed into the generic FAIL ORACLE", A, [("                if n in b30 and h == b30[n]:\n", "                if False:\n")]),
    ("Q5b", "read_s1b: the WRONG PICTURE-END CONSTANT cause collapsed", B, [("            if h == row[2] and row[2] != row[0]:\n", "            if False:\n")]),
    ("Q6", "the rule-L threshold moved (-5,000 -> -5,001)", A, [("LEAD_MIN = -5000\n", "LEAD_MIN = -5001\n")]),
    ("Q6b", "read_s1b: the threshold moved", B, [("FLOOR_US = -5000\n", "FLOOR_US = -5001\n")]),
    ("Q7", "row order swapped: rule L read before row 3's hard failures", A,
     [("    # row 3\n", "    # row 3\n    _mn = next((j for j, x in enumerate(L) if x.startswith(MENU_OPEN)), len(L))\n"
       "    _b = next((x for j, x in S if j < _mn and (aw_lead_late(x)[0] or 0) < LEAD_MIN), None)\n"
       "    if _b is not None and kind != \"h\":\n        return o, result(o, \"FAIL RULE-L\", \"window t=%s; structure %s\" % (STATUS.match(_b).group(1), cck))\n")]),
    ("Q7b", "read_s1b: row order swapped: the Oracle (row 4) read before row 1's SHORT-CAPTURE", B,
     [("        if len(f[\"bf\"]) <= need:\n", "        if False:\n"),
      ("        return out, say_verdict(out, \"PASS (H)\", \"-\", {\"fields\": compared})\n",
       "        if len(f[\"bf\"]) <= need:\n            return out, bad_capture(\"SHORT-CAPTURE\", {\"fields\": len(f[\"bf\"]), \"need\": need})\n"
       "        return out, say_verdict(out, \"PASS (H)\", \"-\", {\"fields\": compared})\n")]),
    ("Q8", "a key ignored (picture_sound_usual)", A, [('    for k, bad, cause in (("picture_sound_usual", "no", "SOUND-NOT-USUAL"), ', '    for k, bad, cause in (')]),
    ("Q8b", "read_s1b: a key ignored (sota_right_strokes_shown)", B, [('    if keys_read and got["sota_right_strokes_shown"] == "no":\n', "    if False:\n")]),
    ("Q9", "the leg's 125 s changed (-> 120)", A, [("LEG_LAST = 125\n", "LEG_LAST = 120\n")]),
    ("Q9b", "read_s1b: the leg's 125 s changed (-> 130)", B, [("LEG_THROUGH = 125\n", "LEG_THROUGH = 130\n")]),
    ("Q10", "the first menu line taken as the last", A, [("    menu = next((i for i, l in enumerate(L) if l.startswith(MENU_OPEN)), len(L))\n",
                                                        "    menu = max([i for i, l in enumerate(L) if l.startswith(MENU_OPEN)] or [len(L)])\n")]),
    ("Q10b", "read_s1b: the first menu line taken as the last", B, [('        if l.startswith("[R0564] menu opened") and f["menu"] is None:\n', '        if l.startswith("[R0564] menu opened"):\n')]),
    ("Q11", "the Oracle compared against the OLD hashes", A, [("            if h != new[n]:\n", "            if h != old.get(n, new[n]):\n")]),
    ("Q11b", "read_s1b: the Oracle compared against the OLD hashes", B, [("            if h == row[0]:\n", "            if h == row[1]:\n")]),
    ("Q12", "the old/new hash sets exchanged", A, [("    return new, old, b30, meta\n", "    return old, new, b30, meta\n")]),
    ("Q12b", "read_s1b: the old and new columns exchanged", B, [("                tab[int(p[1])] = [p[2], p[2], p[2]]\n", "                tab[int(p[1])] = [p[2], p[2], p[2]]\n                tab[int(p[1])][0], tab[int(p[1])][1] = tab[int(p[1])][1], tab[int(p[1])][0]\n"),
                                                             ("                if o != \"-\":\n                    row[1] = o\n", "                if o != \"-\":\n                    row[0] = o\n")]),
    # the readings Gate 3 declared
    ("Q13", "TA-13 undone: 4b (old hashes) not read at the mismatch (the old window reads a generic FAIL ORACLE)", A, [("                if n in old and h == old[n]:\n", "                if False:\n")]),
    ("Q13b", "read_s1b: TA-13 undone", B, [("            if h == row[1] and row[1] != row[0]:\n", "            if False:\n")]),
    ("Q14", "row H dropped (the stage's stop code 5 not read as DENISE-RING)", A, [("            if int(ms.group(1)) == CAPACITY_CODE:\n", "            if False:\n")]),
    ("Q14b", "read_s1b: code 5 not read as DENISE-RING", B, [("        if number(code) == CODE_CAPACITY:\n", "        if False:\n")]),
    ("Q15", "the H capture's length not checked (H_NEED ignored)", A, [("        if len(bf) < need + 1:\n", "        if False:\n")]),
    ("Q16", "the [BF] check word not verified", A, [(' or "%016x" % fnv1a64(l.rsplit(" ", 1)[0]) != mb.group(4)', "")]),
    ("Q16b", "read_s1b: the check word not verified", B, [("\n                    and check_word(l[:len(l) - 17]) == p[4])", ")")]),
    ("Q17", "the P drain wait not read (270 -> 150)", A, [("P_DRAIN_S = 270 ", "P_DRAIN_S = 150 ")]),
    ("Q18", "the Spooky Town check dropped", A, [('        if ld is None or ("sha256=" + SPOOKY_SHA) not in ld:\n', "        if False:\n")]),
    ("Q18b", "read_s1b: the Spooky Town check dropped", B, [('        if not f["loaded"] or (" sha256=" + SPOOKY) not in f["loaded"][0][1]:\n', "        if False:\n")]),
    ("Q19", "NOT WIDENED keys read as decisive (G3-F5 undone)", A, [("        decisive = set()\n", "        pass\n")]),
    ("Q20", "the swap window's ratio judged (R0579 D-16 dropped)", A, [("        if swap and r is not None and r < 100:\n", "        if False:\n")]),
    ("Q20b", "read_s1b: D-16 dropped", B, [("        if in_swap and r is not None and r < 100:\n", "        if False:\n")]),
    ("Q21", "the F leg's NO-LEG not read (an empty leg read as RULE-L-SHORT)", A, [('    if kind == "f" and not leg:\n', "    if False:\n")]),
    ("Q22", "the two readers sharing a function (read_s1b takes read_s1_r0580's statement reader)", B, [("import sys\n", "import sys\nfrom read_s1_r0580 import read_statement as _rs\n")]),
    ("Q23", "the identity line's count not read (two banners pass)", A, [("    if len(ids) > 1:\n", "    if False:\n")]),
    ("Q24", "R0579's 4d dropped (WIDE with n = 4 continues)", A, [("        if nb != N_BUF:\n", "        if False:\n")]),
    # G3-F9 / TA-24: the drives' line on the H capture
    ("Q25", "DF1 connected not read (an H capture with drives.txt on the card reaches the Oracle)", A, [("        if mx is not None and int(mx.group(1)) != 0:\n", "        if False:\n")]),
    ("Q25b", "read_s1b: DF1 connected not read", B, [("        if accepted and int(words[0][9:]) != 0:\n", "        if False:\n")]),
    ("Q26", "the drives' line's count not read (no line passes)", A, [("        if len(xd) != 1:\n", "        if len(xd) > 1:\n")]),
    ("Q26b", "read_s1b: the drives' line's count not read (two lines pass)", B, [('        if len(f["drives"]) != 1:\n', '        if len(f["drives"]) == 0:\n')]),
    ("Q27", "the drives' line's form not read (any text passes)", A, [("        if mx is None and not re.match(", "        if False and not re.match(")]),
    ("Q27b", "read_s1b: the refused form taken as every other text", B, [('        refused = (not accepted and rest.endswith(" - profile a500_pal")', "        refused = (not accepted and True")]),
    # Gate 3 round 2: the sitting S2's row 6S and its P lengths (--s2; sitting plan and spec revision 5.3)
    ("Q28", "S2: row 6S from t = 40 (35 moved by one window)", A, [("S2_FROM_S = 35 ", "S2_FROM_S = 40 ")]),
    ("Q28b", "read_s1b: S2 row 6S from t = 30", B, [("SPOOKY_FROM_S = 35\n", "SPOOKY_FROM_S = 30\n")]),
    ("Q29", "S2: the leg's 365 s moved (-> 360)", A, [("S2_LEG_S = 365 ", "S2_LEG_S = 360 ")]),
    ("Q29b", "read_s1b: S2 the leg's 365 s moved (-> 370)", B, [("SPOOKY_LEG_S = 365\n", "SPOOKY_LEG_S = 370\n")]),
    ("Q30", "S2: row 6S read only past T_F / T_P (the attribution split kept)", A, [("        if s2 and t >= S2_FROM_S:\n", "        if s2 and t > tl:\n")]),
    ("Q30b", "read_s1b: S2 row 6S read only past the limit", B, [('            if s2 and not s["t"] < SPOOKY_FROM_S:', '            if s2 and s["t"] > limit:')]),
    ("Q31", "S2: the P wait not read (485 -> 270)", A, [("(S2_P_DRAIN_S if s2 else P_DRAIN_S)", "P_DRAIN_S")]),
    ("Q31b", "read_s1b: S2 the P wait not read", B, [("(SPOOKY_LEG_S, P_WAIT_END_S2) if s2", "(SPOOKY_LEG_S, P_WAIT_END_S) if s2")]),
    ("Q32", "S2: the leg's length not read (SPOOKY-365-SHORT dropped)", A, [("    if s2 and lastT < S2_LEG_S:\n", "    if False:\n")]),
    ("Q32b", "read_s1b: S2 the leg's length read at S1's 125 s", B, [('("SPOOKY-365-SHORT", SPOOKY_LEG_S) if s2', '("SPOOKY-365-SHORT", LEG_THROUGH) if s2')]),
    ("Q33", "S2: P truncation read at S1's 150 s", A, [("(S2_LEG_S if s2 else P_MIN_S)", "P_MIN_S")]),
    ("Q33b", "read_s1b: S2 P truncation read at S1's 150 s", B, [("(SPOOKY_LEG_S, P_WAIT_END_S2) if s2", "(P_LEG_S, P_WAIT_END_S2) if s2")]),
    ("Q34", "the ratio above 100 not judged in the leg (a recovery's 101 passes)", A, [("or r != 100 or (thr is not None and thr != 0):", "or r < 100 or (thr is not None and thr != 0):")]),
    ("Q34b", "read_s1b: the ratio above 100 not judged", B, [("or r != 100 or (thr is not None and number(thr) != 0):", "or r < 100 or (thr is not None and number(thr) != 0):")]),
    ("Q35", "the command line's --s2 ignored (the sitting reads from the command line)", A, [('opts.get("--golden", GOLDEN), "--s2" in opts)', 'opts.get("--golden", GOLDEN), False)')]),
    ("Q35b", "read_s1b: the command line's --s2 ignored", B, [('want["--hashes"], want["--golden"], s2)', 'want["--hashes"], want["--golden"], False)')]),
]


def run(d):
    r = subprocess.run([sys.executable, "-I", "-B", os.path.join(HERE, "inject_s1_r0580.py"), "--readers", d, "--quiet"], capture_output=True, text=True)
    return r.returncode, (r.stdout + r.stderr).strip().split("\n")


ROOT = os.path.abspath(os.path.join(HERE, "..", "..", "..", ".."))


def copy(to):
    # [TA-23, 2026-12-05: the first run's M0 FAILED (63 cases crashed): unlike R0579's, these readers load R0579's readers, the golden and the hashes
    #  file relative to their own place (ROOT = four levels up). The copy is therefore made at the same depth of a mirror, with the hashes file copied
    #  and R0579's release directory and golden/ linked, unmutated, from the repository]
    os.makedirs(to, exist_ok=True)
    for f in (A, B, "sota_hashes_r0580.txt"):
        shutil.copy(os.path.join(HERE, f), os.path.join(to, f))
    mirror = os.path.abspath(os.path.join(to, "..", "..", "..", ".."))
    for rel in ("releases/R0579_Visible_Area", "golden"):
        dst = os.path.join(mirror, rel)
        if not os.path.lexists(dst):
            os.symlink(os.path.join(ROOT, rel), dst)


ok = True
d0 = os.path.join(W, "M0", "releases", "R0580_Right_Edge", "tests", "target")
copy(d0)
rc, out = run(d0)
print("M0 identity (the unmutated copies): %s - %s" % ("PASS" if rc == 0 else "FAIL", out[-1]))
m0ok = rc == 0
ok &= m0ok
for mid, what, f, edits in M:
    d = os.path.join(W, mid, "releases", "R0580_Right_Edge", "tests", "target")
    copy(d)
    p = os.path.join(d, f)
    s = open(p).read()
    for a, b in edits:
        if s.count(a) != 1:
            print("ERROR %s: anchor found %d times: %r" % (mid, s.count(a), a[:70]))
            sys.exit(2)
        s = s.replace(a, b)
    open(p, "w").write(s)
    rc, out = run(d)
    fl = [l.strip() for l in out if "[FAIL]" in l]
    killed = rc != 0
    print("%s %s: %s - %s" % (mid, what, "KILLED" if killed else "SURVIVED", (fl[0][:150] if fl else out[-1][:150])))
    ok &= killed
shutil.rmtree(W)
print("mutate_read_s1_r0580: M0 %s; %d mutants; %s" % ("PASS" if m0ok else "FAIL", len(M), "every one killed" if ok else "SOME SURVIVED OR M0 FAILED"))
sys.exit(0 if ok else 1)
PY
