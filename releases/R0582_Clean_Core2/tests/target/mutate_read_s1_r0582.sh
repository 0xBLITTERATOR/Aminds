#!/usr/bin/env bash
#
# mutate_read_s1_r0582.sh - R0582 Gate 3 (ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; L1; specs/clean_core2.md revision 3,
# CC-17.5, the reader's own mutants, and CC-16's M-RAT; R0581's mutate_read_s1_r0581.sh shape): each mutant is a set of edits of the readers in a SCRATCH copy
# (read_s1_r0582.py and/or read_s1b_r0582.py; the repository's files are never edited); inject_s1_r0582.py is run on the copy (--readers) and the mutant must be KILLED -
# a case read otherwise than declared, a disagreement between the two readers, a crash, a differing sheet constant, or the structural check. The unmutated copy must
# pass first. An anchor not found exactly once is an ERROR (exit 2), never a pass. Model in force: Opus 5.5.
# THE PAIRS (id ending "AB"): the same reading planted in BOTH readers, so that the two still agree and the sheet constants still match: such a mutant is killed only by
# a case read otherwise than declared - the strong kill. The single-reader mutants (A, B) are killed at the least by the disagreement.
# CC-17.5's list, each planted: a threshold moved (-5,000 to -5,001; 5 to 4 buffers; 365 to 125; 1,800 to 1,801 us); the ladder's order swapped (rank 6 below 7; rank 7
# above 3; rank 6b below 7); a REPORTED row made deciding (R2 or R3 turning a FAIL RULE-L into REPORTED, or a PASS into not-a-pass); "ALSO APPLIES" not printed; rank
# 6b's fl-growth threshold 2 -> 3 and 2 -> 1; rank 6b dropped; a key ignored; streaks_seen read as no; the [R0582] line's len check dropped; the first-violated-window
# rule reversed; the base lead dropped from the print; WARNING flip-span read as "echo"; the two readers sharing a function. Plus the readings Gate 3 declared (X*).
# Usage: bash mutate_read_s1_r0582.sh      exit 0 iff the identity passes and every mutant is killed
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export MR_HERE="${HERE}"
exec python3 -I -B - <<'PY'
import os, shutil, subprocess, sys, tempfile
HERE = os.environ["MR_HERE"]
W = tempfile.mkdtemp(prefix="r0582_rmut.", dir=os.environ.get("TMPDIR"))
A, B = "read_s1_r0582.py", "read_s1b_r0582.py"
ORD = 'ORDER = ("1", "2", "3", "4", "5", "6", "6b", "7", "8", "9")\n'
LAD = 'LADDER = ["1", "2", "3", "4", "5", "6", "6b", "7", "8", "9"]\n'


def lad(new):
    return [(A, [(ORD, 'ORDER = (%s)\n' % ", ".join('"%s"' % x for x in new))]), (B, [(LAD, 'LADDER = [%s]\n' % ", ".join('"%s"' % x for x in new))])]


M = [
    # thresholds
    ("T1-AB", "rule L's threshold -5,000 -> -5,001", [(A, [("LEAD_MIN = -5000\n", "LEAD_MIN = -5001\n")]), (B, [("LIMIT = -5000\n", "LIMIT = -5001\n")])]),
    ("T1c-A", "the comparison < -> <=", [(A, [("(lead is not None and lead < LEAD_MIN)", "(lead is not None and lead <= LEAD_MIN)")])]),
    ("T2-AB", "5 -> 4 buffers", [(A, [("N_BUF = 5\n", "N_BUF = 4\n")]), (B, [("BUFFERS = 5\n", "BUFFERS = 4\n")])]),
    ("T3-AB", "the leg's end 365 -> 125", [(A, [("LEG_END = 365\n", "LEG_END = 125\n")]), (B, [("LEG_T = 365\n", "LEG_T = 125\n")])]),
    ("T3b-AB", "the leg's windows at 10, 120, 350 not required (and its end 365 -> 360)",
     [(A, [("LEG_END = 365\n", "LEG_END = 360\n"), ("LEG_NEED = (10, 120, 350)\n", "LEG_NEED = ()\n")]), (B, [("LEG_T = 365\n", "LEG_T = 360\n"), ("NEED_T = (10, 120, 350)\n", "NEED_T = ()\n")])]),
    ("T4-AB", "C-OUT-OF-MODEL 1,800 -> 1,801 us", [(A, [("FCMAX_MODEL_US = 1800 ", "FCMAX_MODEL_US = 1801 ")]), (B, [("MODEL_C_US = 1800\n", "MODEL_C_US = 1801\n")])]),
    ("T4b-AB", "C-OUT-OF-MODEL 1,800 -> 1,799 us", [(A, [("FCMAX_MODEL_US = 1800 ", "FCMAX_MODEL_US = 1799 ")]), (B, [("MODEL_C_US = 1800\n", "MODEL_C_US = 1799\n")])]),
    ("T5-AB", "the capture's end 390 -> 385", [(A, [("CAPTURE_END = 390 ", "CAPTURE_END = 385 ")]), (B, [("END_T = 390\n", "END_T = 385\n")])]),
    # the ladder
    ("L1-AB", "rank 6 below 7", lad(["1", "2", "3", "4", "5", "6b", "7", "6", "8", "9"])),
    ("L2-AB", "rank 7 above 3", lad(["1", "2", "7", "3", "4", "5", "6", "6b", "8", "9"])),
    ("L3-AB", "rank 6b below 7", lad(["1", "2", "3", "4", "5", "6", "7", "6b", "8", "9"])),
    ("L4-AB", "rank 5 below 6", lad(["1", "2", "3", "4", "6", "5", "6b", "7", "8", "9"])),
    ("L5-AB", "rank 8 above 7", lad(["1", "2", "3", "4", "5", "6", "6b", "8", "7", "9"])),
    # REPORTED made deciding
    ("P1-AB", "R2 turns a FAIL RULE-L into REPORTED", [
        (A, [('        rep.append("REPORTED: R2 C-OUT-OF-MODEL', '        hit.pop("7", None)\n        rep.append("REPORTED: R2 C-OUT-OF-MODEL')]),
        (B, [('        notes.append("REPORTED: R2 C-OUT-OF-MODEL', '        got.pop("7", None)\n        notes.append("REPORTED: R2 C-OUT-OF-MODEL')])]),
    ("P2-AB", "R2 turns a PASS into not-a-pass", [
        (A, [('        rep.append("REPORTED: R2 C-OUT-OF-MODEL', '        hit.setdefault("8", ("NO-STATEMENT", "C-OUT-OF-MODEL", {}))\n        rep.append("REPORTED: R2 C-OUT-OF-MODEL')]),
        (B, [('        notes.append("REPORTED: R2 C-OUT-OF-MODEL', '        got.setdefault("8", ("NO-STATEMENT", "C-OUT-OF-MODEL", {}))\n        notes.append("REPORTED: R2 C-OUT-OF-MODEL')])]),
    ("P3-AB", "R3 turns a FAIL RULE-L into REPORTED", [
        (A, [('        rep.append("REPORTED: R3 LAG', '        hit.pop("7", None)\n        rep.append("REPORTED: R3 LAG')]),
        (B, [('        notes.append("REPORTED: R3 LAG', '        got.pop("7", None)\n        notes.append("REPORTED: R3 LAG')])]),
    ("P4-AB", "R1 NOT TALLER made deciding (a PASS into not-a-pass)", [
        (A, [('            row("4", "grant", False, "not the TALL form (%s): reported, never accepted" % fname)',
              '            row("4", "grant", True, "not the TALL form (%s): reported, never accepted" % fname, "NOT TALLER", fname)')]),
        (B, [('            mark("4", "grant", False, "NOT TALLER %s" % nm)', '            mark("4", "grant", True, "NOT TALLER %s" % nm, "NOT TALLER", nm)')])]),
    # ALSO APPLIES
    ("S1-AB", "ALSO APPLIES not printed (a masked row)", [(A, [("        if r in hit and r != top:\n", "        if False:\n")]), (B, [("        if r in got and r != top:\n", "        if False:\n")])]),
    ("S2-AB", "only the first ALSO APPLIES printed", [(A, [('            out.append("ALSO APPLIES: rank %s %s | CAUSE: %s" % (r, hit[r][0], hit[r][1]))\n',
                                                         '            out.append("ALSO APPLIES: rank %s %s | CAUSE: %s" % (r, hit[r][0], hit[r][1]))\n            break\n')]),
                                                   (B, [('            say.append("ALSO APPLIES: rank %s %s | CAUSE: %s" % (r, got[r][0], got[r][1]))\n',
                                                         '            say.append("ALSO APPLIES: rank %s %s | CAUSE: %s" % (r, got[r][0], got[r][1]))\n            break\n')])]),
    # rank 6b
    ("N1-AB", "rank 6b's fl growth 2 -> 3", [(A, [("NOCLEAN_FL = 2 ", "NOCLEAN_FL = 3 ")]), (B, [("FL_STEP = 2\n", "FL_STEP = 3\n")])]),
    ("N2-AB", "rank 6b's fl growth 2 -> 1", [(A, [("NOCLEAN_FL = 2 ", "NOCLEAN_FL = 1 ")]), (B, [("FL_STEP = 2\n", "FL_STEP = 1\n")])]),
    ("N3-AB", "rank 6b dropped", [(A, [('row("6b", "noclean", nc is not None,', 'row("6b", "noclean", False,')]), (B, [('mark("6b", "noclean", hit6b is not None,', 'mark("6b", "noclean", False,')])]),
    ("N4-AB", "rank 6b read per stat window (fl absolute, not its growth)", [
        (A, [("fb - fa >= NOCLEAN_FL and mx == 0", "fb >= NOCLEAN_FL and mx == 0")]), (B, [("mx == 0 and b - a >= FL_STEP", "mx == 0 and b >= FL_STEP")])]),
    # keys
    ("K1-AB", "a key ignored (tearing_seen)", [(A, [('(("streaks_seen", "STREAKS"), ("tearing_seen", "TEAR"))', '(("streaks_seen", "STREAKS"),)')]),
                                               (B, [('    if ans.get("tearing_seen") == "yes":\n        c6.append("TEAR")\n', '')])]),
    ("K2-AB", "a key ignored (firmware_same)", [(A, [(', ("firmware_same", "no", "FW-CHANGED"))', ')')]),
                                                (B, [('    if ans.get("firmware_same") == "no":\n        c9.append("FW-CHANGED")\n', '')])]),
    ("K3-AB", "a key ignored (lag_noticed)", [(A, [('    if keys.get("lag_noticed") == "yes":\n', '    if False:\n')]), (B, [('    if ans.get("lag_noticed") == "yes":\n', '    if False:\n')])]),
    ("K4-AB", "streaks_seen read as no", [(A, [('if keys.get(k) == "yes"]\n    row("6"', 'if keys.get(k) == "yes" and k != "streaks_seen"]\n    row("6"')]),
                                          (B, [('    if ans.get("streaks_seen") == "yes":\n', '    if ans.get("streaks_seen") == "yes" and False:\n')])]),
    ("K5-AB", "a key dropped from the asked set (stutter_or_flashing_seen)", [
        (A, [('KEYS = ("streaks_seen", "tearing_seen", "stutter_or_flashing_seen", ', 'KEYS = ("streaks_seen", "tearing_seen", ')]),
        (B, [('ASK = ["streaks_seen", "tearing_seen", "stutter_or_flashing_seen", ', 'ASK = ["streaks_seen", "tearing_seen", ')])]),
    # the [R0582] line
    ("C1-AB", "the [R0582] line's len check dropped", [(A, [("        if pb is not None and int(cm.group(3)) != want_len", "        if False and int(cm.group(3)) != want_len")]),
                                                       (B, [("            if g is not None:\n                rows = ", "            if False:\n                rows = ")])]),
    ("C2-AB", "the len taken as height x pitch on the tall frame (568 -> 572 rows)", [(A, [("CLEAN_ROWS_TALL = 568 ", "CLEAN_ROWS_TALL = 572 ")]),
                                                                                      (B, [("TALL_CLEAN_ROWS = 568\n", "TALL_CLEAN_ROWS = 572\n")])]),
    ("C3-AB", "the rule letter not checked", [(A, [("        if cm.group(1) != RULE:\n", "        if False:\n")]), (B, [("            if cl[0] != WANT_RULE:\n", "            if False:\n")])]),
    ("C4-AB", "the [R0582] line not required", [(A, [('        if started:\n            c2.append(("CLEAN-LINE-MISSING", {}))\n', '        pass\n')]),
                                                (B, [('        if flip_started:\n            r2.append(("CLEAN-LINE-MISSING", {}))\n', '        pass\n')])]),
    ("C5-AB", "the [R0582] line required even without a started flip core", [(A, [('        if started:\n            c2.append(("CLEAN-LINE-MISSING", {}))\n',
                                                                                   '        c2.append(("CLEAN-LINE-MISSING", {}))\n')]),
                                                                              (B, [('        if flip_started:\n            r2.append(("CLEAN-LINE-MISSING", {}))\n',
                                                                                   '        r2.append(("CLEAN-LINE-MISSING", {}))\n')])]),
    ("C6-AB", "the [R0582] line accepted twice", [(A, [('        c2.append(("CLEAN-LINE-TWICE", {"count": len(cls)}))\n', '        pass\n')]),
                                                  (B, [('        r2.append(("CLEAN-LINE-TWICE", {"count": len(cleans)}))\n', '        pass\n')])]),
    ("C7-AB", "the banner tag not checked (r0581-f2 accepted)", [(A, [('TAG = "r0582-f"\n', 'TAG = "r0581-f2"\n')]), (B, [('WANT = "r0582-f"\n', 'WANT = "r0581-f2"\n')])]),
    # rule L
    ("R1-AB", "the first violated window rule reversed (the last decides)", [(A, [("            bad = (t, lead, late, r); break\n", "            bad = (t, lead, late, r)\n")]),
                                                                              (B, [("            first = (t, ld, lt, rt)\n            break\n", "            first = (t, ld, lt, rt)\n")])]),
    ("R2-AB", "the base lead dropped from the print", [
        (A, [('            cause = "window t=%d; base lead=%s late=%s; %s; structure %s" % (t, bl, bt, sseen, cck)', '            cause = "window t=%d; %s; structure %s" % (t, sseen, cck)')]),
        (B, [('"window t=%d; base lead=%s late=%s; %s; structure %s" % (t, bl, bt, s_txt, cck)', '"window t=%d; %s; structure %s" % (t, s_txt, cck)')])]),
    ("R3-AB", "the first menu line taken as the last", [(A, [("    menu = next((i for i, l in enumerate(L) if l.startswith(A.MENU_OPEN)), len(L))\n",
                                                              "    menu = max([i for i, l in enumerate(L) if l.startswith(A.MENU_OPEN)] or [len(L)])\n")]),
                                                        (B, [('        if menu_at is None and ln.startswith("[R0564] menu opened"):\n', '        if ln.startswith("[R0564] menu opened"):\n')])]),
    ("R4-AB", "the base's absence read as a PASS", [(A, [('    elif bwin is None:\n        row("7", "rule L", True,', '    elif bwin is None:\n        row("7", "rule L", False,')]),
                                                    (B, [('    elif bw is None:\n        mark("7", "rule L", True,', '    elif bw is None:\n        mark("7", "rule L", False,')])]),
    ("R5-AB", "the cck verdict dropped from the cause", [(A, [("; %s; structure %s\" % (t, bl, bt, sseen, cck)", "; %s; structure NOT-GIVEN\" % (t, bl, bt, sseen)")]),
                                                         (B, [("; %s; structure %s\" % (t, bl, bt, s_txt, cck)", "; %s; structure NOT-GIVEN\" % (t, bl, bt, s_txt)")])]),
    # rank 3 causes
    ("W1-AB", "WARNING flip-span read as echo", [(A, [('            c3.append(("SPAN", ', '            c3.append(("ECHO", ')]), (B, [('        r3.append(("SPAN", ', '        r3.append(("ECHO", ')])]),
    ("W2-AB", "fmis read as span", [(A, [('(("fstall", "FSTALL"), ("fmis", "ECHO"), ("mix", "MIX"))', '(("fstall", "FSTALL"), ("fmis", "SPAN"), ("mix", "MIX"))')]),
                                    (B, [('(("fstall", "FSTALL"), ("fmis", "ECHO"), ("mix", "MIX"))', '(("fstall", "FSTALL"), ("fmis", "SPAN"), ("mix", "MIX"))')])]),
    ("W3-AB", "rank 5's keys not required (MALFORMED dropped)", [(A, [('    row("5", "keys", bool(bad5),', '    row("5", "keys", False,')]),
                                                                 (B, [('    mark("5", "keys", len(miss) > 0,', '    mark("5", "keys", False,')])]),
    # one reader alone
    ("A1-A", "read_s1 only: rank 6b dropped", [(A, [('row("6b", "noclean", nc is not None,', 'row("6b", "noclean", False,')])]),
    ("B1-B", "read_s1b only: the base lead dropped", [(B, [('"window t=%d; base lead=%s late=%s; %s; structure %s" % (t, bl, bt, s_txt, cck)', '"window t=%d; %s; structure %s" % (t, s_txt, cck)')])]),
    ("B2-B", "read_s1b only: the ladder's 6 below 7", [(B, [(LAD, 'LADDER = ["1", "2", "3", "4", "5", "6b", "7", "6", "8", "9"]\n')])]),
    # the two readers sharing a function
    ("F1-B", "the two readers sharing a function (read_s1b defines want_len)", [(B, [("\n\ndef clean_line(ln):\n",
                                                                                        "\n\ndef want_len(height, pitch):\n    return (TALL_CLEAN_ROWS if height >= TALL else height) * pitch\n\n\ndef clean_line(ln):\n")])]),
    ("F2-B", "read_s1b names the first reader", [(B, [('PCLEAN = "[R0582] picture clean: core 2, rule "\n',
                                                       'PCLEAN = "[R0582] picture clean: core 2, rule "\n_PEER = _DIR + "/read_s1_r0582.py"   # borrowed\n')])]),
    ("F3-A", "read_s1 imports a module beyond its own", [(A, [("import importlib.util\n", "import importlib.util\nimport json\n")])]),
]


def run(d):
    r = subprocess.run([sys.executable, "-I", "-B", os.path.join(HERE, "inject_s1_r0582.py"), "--readers", d, "--quiet"], capture_output=True, text=True)
    return r.returncode, (r.stdout + r.stderr).strip().split("\n")


def copy(top):
    """the scratch copy keeps the readers' layout: <top>/R0582_Clean_Core2/tests/target/ holds the two copies, <top>/R0581_Full_Height is a link to the
    repository's (read in place: R0581's readers and the base capture, by the readers' own relative paths); returns the copies' directory"""
    to = os.path.join(top, "R0582_Clean_Core2", "tests", "target")
    os.makedirs(to, exist_ok=True)
    os.symlink(os.path.abspath(os.path.join(HERE, "..", "..", "..", "R0581_Full_Height")), os.path.join(top, "R0581_Full_Height"))
    for f in (A, B):
        shutil.copy(os.path.join(HERE, f), os.path.join(to, f))
    return to


ok = True
d0 = copy(os.path.join(W, "M0"))
rc, out = run(d0)
print("M0 identity (the unmutated copies): %s - %s" % ("PASS" if rc == 0 else "FAIL", out[-1]))
m0ok = rc == 0
ok &= m0ok
strong = 0
for mid, what, plan in M:
    d = copy(os.path.join(W, mid))
    for f, edits in plan:
        p = os.path.join(d, f)
        s = open(p).read()
        for a, b in edits:
            if s.count(a) != 1:
                print("ERROR %s: anchor found %d times in %s: %r" % (mid, s.count(a), f, a[:80]))
                shutil.rmtree(W)
                sys.exit(2)
            s = s.replace(a, b)
        open(p, "w").write(s)
    rc, out = run(d)
    fl = [l.strip() for l in out if "[FAIL]" in l]
    killed = rc != 0
    # a pair killed by a case read otherwise than declared (not only by a disagreement or a constant)
    by_case = [l for l in fl if "declared:" in l and "the readers differ" not in l.split("declared:")[1]]
    if mid.endswith("-AB") and killed and by_case:
        strong += 1
    print("%s %s: %s - %d failing line(s); %s" % (mid, what, "KILLED" if killed else "SURVIVED", len(fl), (by_case or fl or out)[0][:170]))
    ok &= killed
shutil.rmtree(W)
pairs = sum(1 for m in M if m[0].endswith("-AB"))
ok &= strong == pairs          # a pair killed only by a constant or a crash is not killed by the injected set
print("mutate_read_s1_r0582: M0 %s; %d mutants (%d pairs, %d of them killed by a case read otherwise than declared); %s"
      % ("PASS" if m0ok else "FAIL", len(M), pairs, strong, "every one killed, every pair by a case" if ok else "SOME SURVIVED, A PAIR NOT KILLED BY A CASE, OR M0 FAILED"))
sys.exit(0 if ok else 1)
PY
