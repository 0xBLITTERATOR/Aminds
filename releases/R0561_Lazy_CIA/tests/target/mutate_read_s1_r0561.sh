#!/usr/bin/env bash
#
# mutate_read_s1_r0561.sh - R0561's sitting S1 (ADR-0022 Amendment A1, RATIFIED 2026-11-15; his "a: la porto avanti", 2026-12-08; docs/gate4/run_sheet_s1.txt),
# the readers' own mutants, R0582's mutate_read_s1_r0582.sh shape (read, not edited): each mutant is a set of edits of the readers in a SCRATCH copy
# (read_s1_r0561.py and/or read_s1b_r0561.py; the repository's files are never edited); inject_s1_r0561.py is run on the copy (--readers) and the mutant must be
# KILLED - a case read otherwise than declared, a disagreement between the two readers, a crash, a differing sheet constant, or the structural check. The
# unmutated copy must pass first (M0). An anchor not found exactly once is an ERROR (exit 2), never a pass. Model in force: Opus 5.5.
# THE PAIRS (id ending "AB"): the same reading planted in BOTH readers, so that the two still agree: such a mutant must be killed by a case read otherwise than
# declared (the strong kill); a pair killed only by a constant or a crash fails this script. The single-reader mutants (A, B) are killed at the least by the
# disagreement. Planted: the thresholds (-5,000; 5 buffers; 365; 390; 35; the 784 width); the ladder's order; a REPORTED row made deciding (a window worse
# than the base, a negative mean); the R2 difference's sign, its window, its absence; R3's floor mean; ALSO APPLIES not printed; a key ignored, dropped, or
# read with the wrong polarity; the [R0582] line's checks; the banner accepting the base image; the grant's NOT-TALLER accepted or made a STOP; rule L's first
# window, its menu, its ratio, the base's absence, the base's sha256, the base lead and the structure verdict in the cause; the rank-3 causes; the two
# readers sharing a function or naming each other.
# Usage: bash mutate_read_s1_r0561.sh      exit 0 iff M0 passes and every mutant is killed (every pair by a case)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export MR_HERE="${HERE}"
exec python3 -I -B - <<'PY'
import os, shutil, subprocess, sys, tempfile
HERE = os.environ["MR_HERE"]
W = tempfile.mkdtemp(prefix="r0561_rmut.", dir=os.environ.get("TMPDIR"))
A, B = "read_s1_r0561.py", "read_s1b_r0561.py"
ORD = 'ORDER = ("1", "2", "3", "4", "5", "6", "7")\n'
LAD = 'LADDER = ["1", "2", "3", "4", "5", "6", "7"]\n'


def lad(new):
    return [(A, [(ORD, 'ORDER = (%s)\n' % ", ".join('"%s"' % x for x in new))]), (B, [(LAD, 'LADDER = [%s]\n' % ", ".join('"%s"' % x for x in new))])]


M = [
    # thresholds
    ("T1-AB", "rule L's threshold -5,000 -> -5,001", [(A, [("LEAD_MIN = -5000\n", "LEAD_MIN = -5001\n")]), (B, [("LIMIT = -5000\n", "LIMIT = -5001\n")])]),
    ("T1c-A", "the comparison < -> <=", [(A, [("(lead is not None and lead < LEAD_MIN)", "(lead is not None and lead <= LEAD_MIN)")])]),
    ("T2-AB", "5 -> 4 buffers", [(A, [("N_BUF = 5\n", "N_BUF = 4\n")]), (B, [("BUFFERS = 5\n", "BUFFERS = 4\n")])]),
    ("T3-AB", "the leg's end 365 -> 125", [(A, [("LEG_END = 365\n", "LEG_END = 125\n")]), (B, [("LEG_T = 365\n", "LEG_T = 125\n")])]),
    ("T3b-AB", "the windows 10, 120, 350 not required (and the end 365 -> 360)",
     [(A, [("LEG_END = 365\n", "LEG_END = 360\n"), ("LEG_NEED = (10, 120, 350)\n", "LEG_NEED = ()\n")]), (B, [("LEG_T = 365\n", "LEG_T = 360\n"), ("NEED_T = (10, 120, 350)\n", "NEED_T = ()\n")])]),
    ("T5-AB", "the capture's end 390 -> 385", [(A, [("CAPTURE_END = 390\n", "CAPTURE_END = 385\n")]), (B, [("END_T = 390\n", "END_T = 385\n")])]),
    ("T6-AB", "throttled judged from t=30, not 35", [(A, [("THR_FROM = 35\n", "THR_FROM = 30\n")]), (B, [("THROTTLE_FROM = 35\n", "THROTTLE_FROM = 30\n")])]),
    ("T7-AB", "the shipped width 784 -> 796 (a padded grant not reported)", [(A, [("TALL_W = 784\n", "TALL_W = 796\n")]), (B, [("WIDE = 784\n", "WIDE = 796\n")])]),
    # the ladder
    ("L1-AB", "rank 5 (his answers) below rule L", lad(["1", "2", "3", "4", "6", "5", "7"])),
    ("L2-AB", "rank 6 (rule L) above 3", lad(["1", "2", "6", "3", "4", "5", "7"])),
    ("L3-AB", "rank 4 (the grant) below 5", lad(["1", "2", "3", "5", "4", "6", "7"])),
    ("L4-AB", "rank 7 (the statement) above rule L", lad(["1", "2", "3", "4", "5", "7", "6"])),
    ("L5-AB", "rank 3 (STOP) below 4", lad(["1", "2", "4", "3", "5", "6", "7"])),
    # REPORTED made deciding
    ("P1-AB", "a window worse than the base turns into a FAIL", [
        (A, [("            if d > 0:\n                better += 1\n", '            if d < 0:\n                hit.setdefault("6", ("FAIL RULE-L", "WORSE-THAN-BASE", {}))\n            if d > 0:\n                better += 1\n')]),
        (B, [("            if df > 0:\n                up += 1\n", '            if df < 0:\n                got.setdefault("6", ("FAIL RULE-L", "WORSE-THAN-BASE", {}))\n            if df > 0:\n                up += 1\n')])]),
    ("P2-AB", "a negative mean difference turns a PASS into not-a-pass", [
        (A, [('    rep.append("REPORTED: R3 ', '    if diffs and sum(diffs) < 0:\n        hit.setdefault("7", ("NO-STATEMENT", "MEAN-WORSE", {}))\n    rep.append("REPORTED: R3 ')]),
        (B, [('    notes.append("REPORTED: R3 ', '    if n_cmp and total < 0:\n        got.setdefault("7", ("NO-STATEMENT", "MEAN-WORSE", {}))\n    notes.append("REPORTED: R3 ')])]),
    # REPORTED's own digits
    ("D1-AB", "the R2 difference's sign reversed (base - lead)", [(A, [("else lead - bl\n", "else bl - lead\n")]), (B, [("df = ld - bl if", "df = bl - ld if")])]),
    ("D2-AB", "the R2 line compared with the base's previous window", [(A, [("bl, bt = (bwin or {}).get(t, (None, None))", "bl, bt = (bwin or {}).get(t - 5, (None, None))")]),
                                                                        (B, [("bl, bt = (bw or {}).get(t, (None, None))", "bl, bt = (bw or {}).get(t - 5, (None, None))")])]),
    ("D3-AB", "the R2 lines not printed", [(A, [('        rep.append("REPORTED: R2 t=', '        (lambda *a: None)("REPORTED: R2 t=')]),
                                           (B, [('        notes.append("REPORTED: R2 t=', '        (lambda *a: None)("REPORTED: R2 t=')])]),
    ("D4-AB", "R3's mean truncated toward zero, not floored", [(A, [("sum(diffs) // len(diffs)", "int(sum(diffs) / len(diffs))")]), (B, [("total // n_cmp", "int(total / n_cmp)")])]),
    # ALSO APPLIES
    ("S1-AB", "ALSO APPLIES not printed (a masked row)", [(A, [("        if r in hit and r != top:\n", "        if False:\n")]), (B, [("        if r in got and r != top:\n", "        if False:\n")])]),
    ("S2-AB", "only the first ALSO APPLIES printed", [(A, [('            out.append("ALSO APPLIES: rank %s %s | CAUSE: %s" % (r, hit[r][0], hit[r][1]))\n',
                                                         '            out.append("ALSO APPLIES: rank %s %s | CAUSE: %s" % (r, hit[r][0], hit[r][1]))\n            break\n')]),
                                                   (B, [('            say.append("ALSO APPLIES: rank %s %s | CAUSE: %s" % (r, got[r][0], got[r][1]))\n',
                                                         '            say.append("ALSO APPLIES: rank %s %s | CAUSE: %s" % (r, got[r][0], got[r][1]))\n            break\n')])]),
    # his answers
    ("K1-AB", "a key ignored (tearing_seen)", [(A, [('(("tearing_seen", "yes", "TEAR"), ', '(')]), (B, [('    if ans.get("tearing_seen") == "yes":\n        c5.append("TEAR")\n', '')])]),
    ("K2-AB", "a key ignored (firmware_same)", [(A, [('("firmware_same", "no", "FW-CHANGED"))', ')')]), (B, [('    if ans.get("firmware_same") == "no":\n        c5.append("FW-CHANGED")\n', '')])]),
    ("K3-AB", "a key dropped from the asked set (stutter_or_flashing_seen)", [(A, [('KEYS = ("tearing_seen", "stutter_or_flashing_seen", ', 'KEYS = ("tearing_seen", ')]),
                                                                              (B, [('ASK = ["tearing_seen", "stutter_or_flashing_seen", ', 'ASK = ["tearing_seen", ')])]),
    ("K4-AB", "picture_sound_usual read with the wrong polarity", [(A, [('("picture_sound_usual", "no", "SOUND-NOT-USUAL")', '("picture_sound_usual", "yes", "SOUND-NOT-USUAL")')]),
                                                                    (B, [('if ans.get("picture_sound_usual") == "no":', 'if ans.get("picture_sound_usual") == "yes":')])]),
    # the image
    ("C1-AB", "the [R0582] line's len check dropped", [(A, [('        if pb is not None and int(cm.group(3)) != R82.want_len(pb["height"], pb["pitch"]):\n', "        if False:\n")]),
                                                       (B, [("            if g is not None:\n                rows = ", "            if False:\n                rows = ")])]),
    ("C3-AB", "the clean's rule letter not checked", [(A, [("        if cm.group(1) != RULE:\n", "        if False:\n")]), (B, [("            if cl[0] != WANT_RULE:\n", "            if False:\n")])]),
    ("C4-AB", "the [R0582] line not required", [(A, [('        if started:\n            c2.append(("CLEAN-LINE-MISSING", {}))\n', '        pass\n')]),
                                                (B, [('        if flip_started:\n            r2.append(("CLEAN-LINE-MISSING", {}))\n', '        pass\n')])]),
    ("C6-AB", "the [R0582] line accepted twice", [(A, [('        c2.append(("CLEAN-LINE-TWICE", {"count": len(cls)}))\n', '        pass\n')]),
                                                  (B, [('        r2.append(("CLEAN-LINE-TWICE", {"count": len(cleans)}))\n', '        pass\n')])]),
    ("C7-AB", "the banner tag accepts the base image r0582-f", [(A, [('TAG = "r0561-f"\n', 'TAG = "r0582-f"\n')]), (B, [('WANT = "r0561-f"\n', 'WANT = "r0582-f"\n')])]),
    # the grant
    ("G1-AB", "NOT TALLER accepted (the configuration not checked)", [
        (A, [('            row("4", "grant", True, "not the TALL form (%s): not the shipped configuration" % fname,', '            row("4", "grant", False, "not the TALL form (%s): not the shipped configuration" % fname,')]),
        (B, [('            mark("4", "grant", True, "NOT TALLER %s" % nm,', '            mark("4", "grant", False, "NOT TALLER %s" % nm,')])]),
    ("G2-AB", "NOT TALLER made a STOP, not a repeat", [(A, [('% fname, inv[0], inv[1] + "NOT-TALLER"', '% fname, "STOP", "NOT-TALLER"')]),
                                                       (B, [('% nm, soft, pre + "NOT-TALLER"', '% nm, "STOP", "NOT-TALLER"')])]),
    # rule L
    ("R1-AB", "the first violated window rule reversed (the last decides)", [(A, [("            bad = (t, lead, late, r); break\n", "            bad = (t, lead, late, r)\n")]),
                                                                              (B, [("            first = (t, ld, lt, rt)\n            break\n", "            first = (t, ld, lt, rt)\n")])]),
    ("R2-AB", "the base lead dropped from the cause", [(A, [('"window t=%d; base lead=%s late=%s; structure %s" % (t, bl, bt, cck)', '"window t=%d; structure %s" % (t, cck)')]),
                                                        (B, [('"window t=%d; base lead=%s late=%s; structure %s" % (t, bl, bt, cck)', '"window t=%d; structure %s" % (t, cck)')])]),
    ("R3-AB", "the last menu opening taken as the leg's end", [(A, [("    menu = next((i for i, l in enumerate(L) if l.startswith(A.MENU_OPEN)), len(L))\n",
                                                                     "    menu = max([i for i, l in enumerate(L) if l.startswith(A.MENU_OPEN)] or [len(L)])\n")]),
                                                               (B, [('        if menu_at is None and ln.startswith("[R0564] menu opened"):\n', '        if ln.startswith("[R0564] menu opened"):\n')])]),
    ("R4-AB", "the base's absence read as a PASS", [(A, [('    elif bwin is None:\n        row("6", "rule L", True,', '    elif bwin is None:\n        row("6", "rule L", False,')]),
                                                    (B, [('    elif bw is None:\n        mark("6", "rule L", True,', '    elif bw is None:\n        mark("6", "rule L", False,')])]),
    ("R5-AB", "the cck verdict dropped from the cause", [(A, [('structure %s" % (t, bl, bt, cck)', 'structure NOT-GIVEN" % (t, bl, bt)')]),
                                                         (B, [('structure %s" % (t, bl, bt, cck)', 'structure NOT-GIVEN" % (t, bl, bt)')])]),
    ("R6-AB", "the base's sha256 not checked", [(A, [("    if hashlib.sha256(raw).hexdigest() != BASE_SHA:\n", "    if False:\n")]),
                                                (B, [("    if hashlib.sha256(data).hexdigest() != BASE_SHA256:\n", "    if False:\n")])]),
    ("R7-AB", "rule L's ratio condition dropped", [(A, [("lead < LEAD_MIN) or r != 100 or", "lead < LEAD_MIN) or")]), (B, [("ld < LIMIT) or rt != 100 or", "ld < LIMIT) or")])]),
    ("R8-AB", "the menu ignored (the leg always to t=365)", [(A, [("if i < menu and tof(l) <= LEG_END]", "if tof(l) <= LEG_END]")]),
                                                             (B, [("if i < stop and t <= LEG_T]", "if t <= LEG_T]")])]),
    # rank 3 causes
    ("W1-AB", "WARNING flip-span read as echo", [(A, [('            c3.append(("SPAN", ', '            c3.append(("ECHO", ')]), (B, [('        r3.append(("SPAN", ', '        r3.append(("ECHO", ')])]),
    ("W2-AB", "fmis read as span", [(A, [('(("fstall", "FSTALL"), ("fmis", "ECHO"), ("mix", "MIX"))', '(("fstall", "FSTALL"), ("fmis", "SPAN"), ("mix", "MIX"))')]),
                                    (B, [('(("fstall", "FSTALL"), ("fmis", "ECHO"), ("mix", "MIX"))', '(("fstall", "FSTALL"), ("fmis", "SPAN"), ("mix", "MIX"))')])]),
    # one reader alone
    ("A1-A", "read_s1 only: the grant row dropped", [(A, [('            row("4", "grant", True, "not the TALL form', '            row("4", "grant", False, "not the TALL form')])]),
    ("B1-B", "read_s1b only: the base lead dropped", [(B, [('"window t=%d; base lead=%s late=%s; structure %s" % (t, bl, bt, cck)', '"window t=%d; structure %s" % (t, cck)')])]),
    ("B2-B", "read_s1b only: the ladder's 5 below 6", [(B, [(LAD, 'LADDER = ["1", "2", "3", "4", "6", "5", "7"]\n')])]),
    # the two readers' independence
    ("F1-B", "the two readers sharing a function (read_s1b defines fmt)", [(B, [("\n\ndef s(v):\n", "\n\ndef fmt(v):\n    return s(v)\n\n\ndef s(v):\n")])]),
    ("F2-B", "read_s1b names the first reader", [(B, [('WANT = "r0561-f"\n', 'WANT = "r0561-f"\n_PEER = _DIR + "/read_s1_r0561.py"   # borrowed\n')])]),
    ("F3-A", "read_s1 imports a module beyond its own", [(A, [("import hashlib\nimport importlib.util\n", "import hashlib\nimport importlib.util\nimport json\n")])]),
]


def run(d):
    r = subprocess.run([sys.executable, "-I", "-B", os.path.join(HERE, "inject_s1_r0561.py"), "--readers", d, "--quiet"], capture_output=True, text=True)
    return r.returncode, (r.stdout + r.stderr).strip().split("\n")


def copy(top):
    """the scratch copy keeps the readers' layout: <top>/R0561_Lazy_CIA/tests/target/ holds the two copies and a link to the base capture; <top>/R0582_Clean_Core2
    and <top>/R0581_Full_Height are links to the repository's (read in place, by the readers' own relative paths); returns the copies' directory"""
    to = os.path.join(top, "R0561_Lazy_CIA", "tests", "target")
    os.makedirs(to, exist_ok=True)
    rel = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
    for r in ("R0582_Clean_Core2", "R0581_Full_Height"):
        os.symlink(os.path.join(rel, r), os.path.join(top, r))
    os.symlink(os.path.join(HERE, "r0582_s1_f2.log"), os.path.join(to, "r0582_s1_f2.log"))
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
    by_case = [l for l in fl if "declared:" in l and "the readers differ" not in l.split("declared:")[1]]
    if mid.endswith("-AB") and killed and by_case:
        strong += 1
    print("%s %s: %s - %d failing line(s); %s" % (mid, what, "KILLED" if killed else "SURVIVED", len(fl), (by_case or fl or out)[0][:170]))
    ok &= killed
shutil.rmtree(W)
pairs = sum(1 for m in M if m[0].endswith("-AB"))
ok &= strong == pairs
print("mutate_read_s1_r0561: M0 %s; %d mutants (%d pairs, %d of them killed by a case read otherwise than declared); %s"
      % ("PASS" if m0ok else "FAIL", len(M), pairs, strong, "every one killed, every pair by a case" if ok else "SOME SURVIVED, A PAIR NOT KILLED BY A CASE, OR M0 FAILED"))
sys.exit(0 if ok else 1)
PY
