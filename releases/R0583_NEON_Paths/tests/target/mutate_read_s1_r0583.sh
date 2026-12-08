#!/usr/bin/env bash
#
# mutate_read_s1_r0583.sh - R0583 Gate 3 (ADR-0094, RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)"; form B; specs/neon_paths.md revision 4, NP-14.4;
# docs/gate1/sitting_plan.txt revision 3; mutate_read_s1_r0582.sh's shape): each mutant is a set of edits of the readers in a SCRATCH copy (read_s1_r0583.py and/or
# read_s1b_r0583.py; the repository's files are never edited); inject_s1_r0583.py is run on the copy (--readers) and the mutant must be KILLED - a case read
# otherwise than declared, a disagreement between the two readers, a crash, a differing sheet constant, or the structural check. The unmutated copy must pass first.
# An anchor not found exactly once is an ERROR (exit 2), never a pass. Model in force: Opus 5.5.
# THE PAIRS (id ending "AB"): the same reading planted in BOTH readers, so that the two still agree: such a mutant is killed only by a case read otherwise than
# declared - the strong kill; every pair must be killed that way. The single-reader mutants (A, B) are killed at the least by the disagreement.
# The list: the thresholds (-5,000; 365; 390; t = 35; EC 0x07); the ladder's order (his words below rule L; the faults below his words; rule L below the statement;
# the image below the faults; the capture below his words); ALSO APPLIES not printed; the banner token (not checked; searched outside the brackets; read as a
# substring; the tag); the NEON reading (the core-0 trap not named; a data abort read as NEON; the core not read; only the first latched fault of a line; the stall
# read as NEON - the plan's g7 "the reader does not confuse the two"; the esr grammar loosened); the halt (a FATAL halt excusing the short capture, the withdrawn D-R1; no short capture read); his words
# (sprites, sound, NOT-USUAL ignored; a key dropped); rule L (the last violation decides; R0582's lead dropped from the cause; the base's absence read as a PASS;
# the cck verdict dropped; the menu ignored; the worst dropped); a REPORTED row made deciding (R3, R4); rank 3n dropped; fmis read as span; one reader alone; the
# two readers sharing a function, naming each other, importing beyond their own.
# Usage: bash mutate_read_s1_r0583.sh      exit 0 iff the identity passes and every mutant is killed (every pair by a case)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export MR_HERE="${HERE}"
exec python3 -I -B - <<'PY'
import os, shutil, subprocess, sys, tempfile
HERE = os.environ["MR_HERE"]
W = tempfile.mkdtemp(prefix="r0583_rmut.", dir=os.environ.get("TMPDIR"))
A, B = "read_s1_r0583.py", "read_s1b_r0583.py"
ORD = 'ORDER = ("1", "2", "3", "3g", "3n", "4", "5", "6")\n'
LAD = 'LADDER = ["1", "2", "3", "3g", "3n", "4", "5", "6"]\n'


def lad(new):
    return [(A, [(ORD, 'ORDER = (%s)\n' % ", ".join('"%s"' % x for x in new))]), (B, [(LAD, 'LADDER = [%s]\n' % ", ".join('"%s"' % x for x in new))])]


def both(a_old, a_new, b_old, b_new):
    return [(A, [(a_old, a_new)]), (B, [(b_old, b_new)])]


M = [
    # thresholds
    ("T1-AB", "rule L's threshold -5,000 -> -5,001", both("LEAD_MIN = -5000\n", "LEAD_MIN = -5001\n", "LIMIT = -5000\n", "LIMIT = -5001\n")),
    ("T1c-A", "the comparison < -> <=", [(A, [("(lead is not None and lead < LEAD_MIN)", "(lead is not None and lead <= LEAD_MIN)")])]),
    ("T3-AB", "the leg's end 365 -> 360", both("LEG_END = 365\n", "LEG_END = 360\n", "LEG_T = 365\n", "LEG_T = 360\n")),
    ("T5-AB", "the capture's end 390 -> 385", both("CAPTURE_END = 390\n", "CAPTURE_END = 385\n", "END_T = 390\n", "END_T = 385\n")),
    ("T6-AB", "throttled read from t = 30, not 35", both("THR_FROM = 35\n", "THR_FROM = 30\n", "THROTTLE_FROM = 35\n", "THROTTLE_FROM = 30\n")),
    ("T7-AB", "the NEON EC 0x07 -> 0x25", both("EC_FPSIMD = 0x07\n", "EC_FPSIMD = 0x25\n", "                    if ec == 7:\n", "                    if ec == 0x25:\n")),
    # the ladder
    ("L1-AB", "his words below rule L", lad(["1", "2", "3", "3g", "3n", "5", "4", "6"])),
    ("L2-AB", "the hard faults below his words", lad(["1", "2", "3g", "3n", "4", "3", "5", "6"])),
    ("L3-AB", "rule L below the statement", lad(["1", "2", "3", "3g", "3n", "4", "6", "5"])),
    ("L4-AB", "the image below the hard faults", lad(["1", "3", "2", "3g", "3n", "4", "5", "6"])),
    ("L5-AB", "the capture below his words", lad(["2", "3", "3g", "3n", "4", "1", "5", "6"])),
    ("S1-AB", "ALSO APPLIES not printed (a masked row)", both("        if r in hit and r != top:\n", "        if False:\n", "        if r in got and r != top:\n", "        if False:\n")),
    # the banner token
    ("K1-AB", "the token not checked", both("        if ntok != 1:\n", "        if False:\n", "        if n_simd != 1:\n", "        if False:\n")),
    ("K2-AB", "the token searched in the whole banner, not inside the brackets",
     both("ntok = (mb.group(1).split() if mb else []).count(TOKEN.strip())", "ntok = ids[0].split().count(TOKEN.strip())",
          'n_simd = inside.split(" ").count(SIMD)', 'n_simd = body.split(" ").count(SIMD)')),
    ("K3-AB", "the token read as a substring (simd=neon2 accepted)",
     both("ntok = (mb.group(1).split() if mb else []).count(TOKEN.strip())", 'ntok = (mb.group(1) if mb else "").count(TOKEN.strip())',
          'n_simd = inside.split(" ").count(SIMD)', "n_simd = inside.count(SIMD)")),
    ("K4-AB", "the tag r0582-f accepted (R0582's image read as this one)", both('TAG = "r0583-f"\n', 'TAG = "r0582-f"\n', 'WANT = "r0583-f"\n', 'WANT = "r0582-f"\n')),
    # the NEON reading
    ("N1-AB", "the core-0 trap not named (read as any FATAL)", both('        if mf and mf.group(2) == "fp-simd-trap":\n', "        if False:\n",
                                                                   '            if e0 == "fp-simd-trap":\n', "            if False:\n")),
    ("N2-AB", "a core-0 data abort read as NEON", both('        if mf and mf.group(2) == "fp-simd-trap":\n', '        if mf and mf.group(2) in ("fp-simd-trap", "dabt-same"):\n',
                                                     '            if e0 == "fp-simd-trap":\n', '            if e0 in ("fp-simd-trap", "dabt-same"):\n')),
    ("N3-AB", "the core of a latched trap not read (always 0)", both("            neon = (int(mw.group(1)), i); break\n", "            neon = (0, i); break\n",
                                                                    "                        neon, neon_here = (core, i + 1), True\n", "                        neon, neon_here = (0, i + 1), True\n")),
    ("N4-AB", "only the first latched fault of a line read", both("for w in WARN_SMP.finditer(l) if", "for w in list(WARN_SMP.finditer(l))[:1] if",
                                                                 "                for core, ec in latched_faults(ln):\n", "                for core, ec in latched_faults(ln)[:1]:\n")),
    ("N5-AB", "the cores-stall read as NEON (g7: the reader confuses the two)", both('            c3.append(("CORES-STALL", ', '            c3.append(("NEON-NOT-EXECUTED", ',
                                                                                    '        r3.append(("CORES-STALL", ', '        r3.append(("NEON-NOT-EXECUTED", ')),
    ("N6-AB", "the core-0 esr grammar loosened (no 0x, lower case)",
     both("esr=0x([0-9A-F]{8}) .* ec=", "esr=(?:0x)?([0-9A-Fa-f]{8}) .* ec=",
          '    if len(ecs) != 1 or len(esr) != 1 or len(esr[0]) != 8 or any(ch not in "0123456789ABCDEF" for ch in esr[0]):\n', "    if len(ecs) != 1:\n")),
    # the halt
    # [Gate 3 TA-6: H1 was "D-R1 dropped" and H2 "every short capture excused" while the readers excused a halted capture; with that withdrawn (R0582's
    #  ranking, his "lascia cosi'" on R0582's F-7) H1 is D-R1 put back, and H2 the short test removed.]
    ("H1-AB", "a FATAL halt excusing the short capture (the withdrawn D-R1 put back)",
     both("    if last_t < CAPTURE_END:\n", '    if last_t < CAPTURE_END and not any("FATAL" in l for l in L):\n',
          "    if tmax < END_T:", '    if tmax < END_T and not any("FATAL" in x for x in lines):')),
    ("H2-AB", "no short capture read at all", both("    if last_t < CAPTURE_END:\n", "    if False:\n", "    if tmax < END_T:", "    if False:")),
    # his words
    ("W1-AB", "sprites_wrong ignored", both('(("sprites_wrong", "yes", "SPRITES"), ', "(", '    if ans.get("sprites_wrong") == "yes":\n        c4.append("SPRITES")\n', "")),
    ("W2-AB", "sound_wrong ignored", both('("sound_wrong", "yes", "SOUND"), ', "", '    if ans.get("sound_wrong") == "yes":\n        c4.append("SOUND")\n', "")),
    ("W3-AB", "picture_sound_usual no ignored", both(',\n                            ("picture_sound_usual", "no", "NOT-USUAL"))', ")",
                                                     '    if ans.get("picture_sound_usual") == "no":\n        c4.append("NOT-USUAL")\n', "")),
    ("W4-AB", "a key dropped from the asked set (firmware_same)",
     both('"streaks_or_tearing_seen", "firmware_same")\n', '"streaks_or_tearing_seen")\n', '"streaks_or_tearing_seen", "firmware_same"]\n', '"streaks_or_tearing_seen"]\n')),
    # rule L
    ("R1-AB", "the last violated window decides", both("        if bad is None and ((lead", "        if ((lead", "        if first is None and ((ld", "        if ((ld")),
    ("R2-AB", "R0582's lead dropped from the cause", both('"window t=%d; R0582 lead=%s late=%s; structure %s" % (t, bl, bt, cck)', '"window t=%d; structure %s" % (t, cck)',
                                                         '"window t=%d; R0582 lead=%s late=%s; structure %s" % (t, bl, bt, cck)', '"window t=%d; structure %s" % (t, cck)')),
    ("R3-AB", "the base's absence read as a PASS", both('    elif bwin is None:\n        row("5", "rule L", True,', '    elif bwin is None:\n        row("5", "rule L", False,',
                                                        '    elif bw is None:\n        mark("5", "rule L", True,', '    elif bw is None:\n        mark("5", "rule L", False,')),
    ("R4-AB", "the cck verdict dropped from the cause", both('structure %s" % (t, bl, bt, cck)', 'structure NOT-GIVEN" % (t, bl, bt)',
                                                             'structure %s" % (t, bl, bt, cck)', 'structure NOT-GIVEN" % (t, bl, bt)')),
    ("R5-AB", "the menu ignored (the leg runs past it)", both("    menu = next((i for i, l in enumerate(L) if l.startswith(A.MENU_OPEN)), len(L))\n", "    menu = len(L)\n",
                                                              "    stop = menu_at if menu_at is not None else len(lines)\n", "    stop = len(lines)\n")),
    ("R6-AB", "the worst window dropped from the digits", both('        wd = {"worst_t": worst[0], "worst_lead": worst[1]} if worst else {}\n', "        wd = {}\n",
                                                               '        if low is not None:\n            dg["worst_t"], dg["worst_lead"] = low\n', "")),
    # a REPORTED row made deciding
    ("P1-AB", "R3 STUTTER turns a PASS into a STOP", both('        rep.append("REPORTED: R3 STUTTER', '        hit.setdefault("4", ("STOP-STATEMENT", "STUTTER", {}))\n        rep.append("REPORTED: R3 STUTTER',
                                                         '        notes.append("REPORTED: R3 STUTTER', '        got.setdefault("4", ("STOP-STATEMENT", "STUTTER", {}))\n        notes.append("REPORTED: R3 STUTTER')),
    ("P2-AB", "R4 FW-CHANGED turns a PASS into a STOP", both('        rep.append("REPORTED: R4 FW', '        hit.setdefault("3", ("STOP", "FW-CHANGED", {}))\n        rep.append("REPORTED: R4 FW',
                                                            '        notes.append("REPORTED: R4 FW', '        got.setdefault("3", ("STOP", "FW-CHANGED", {}))\n        notes.append("REPORTED: R4 FW')),
    # rank 3 and 3n
    ("X1-AB", "rank 3n dropped", both('    row("3n", "noclean", nc is not None,', '    row("3n", "noclean", False,', '    mark("3n", "noclean", hit3n is not None,', '    mark("3n", "noclean", False,')),
    ("X2-AB", "fmis read as span", both('("fmis", "ECHO")', '("fmis", "SPAN")', '("fmis", "ECHO")', '("fmis", "SPAN")')),
    ("X3-AB", "the tall grant's n not checked", both("        if tall_form and nb != N_BUF:\n", "        if False:\n", "        elif tall and n != BUFFERS:\n", "        elif False:\n")),   # Gate 3 TA-4: B's anchor is an elif since the fix
    # one reader alone
    ("A1-A", "read_s1 only: rank 3n dropped", [(A, [('    row("3n", "noclean", nc is not None,', '    row("3n", "noclean", False,')])]),
    ("A2-A", "read_s1 only: the token not checked", [(A, [("        if ntok != 1:\n", "        if False:\n")])]),
    ("B1-B", "read_s1b only: his words below rule L", [(B, [(LAD, 'LADDER = ["1", "2", "3", "3g", "3n", "5", "4", "6"]\n')])]),
    ("B2-B", "read_s1b only: the core of a latched trap not read", [(B, [("                        neon, neon_here = (core, i + 1), True\n",
                                                                          "                        neon, neon_here = (0, i + 1), True\n")])]),
    # the two readers sharing a function, naming each other, importing beyond their own
    ("F1-B", "the two readers sharing a function (read_s1b defines context)", [(B, [("\n\ndef mid(xs):\n", "\n\ndef context(leg, tof, bwin):\n    return None\n\n\ndef mid(xs):\n")])]),
    ("F2-B", "read_s1b names the first reader", [(B, [('PWARN = " WARNING smp: core "\n', 'PWARN = " WARNING smp: core "\n_PEER = _DIR + "/read_s1_r0583.py"   # borrowed\n')])]),
    ("F3-A", "read_s1 imports a module beyond its own", [(A, [("import importlib.util\n", "import importlib.util\nimport json\n")])]),
]


def run(d):
    r = subprocess.run([sys.executable, "-I", "-B", os.path.join(HERE, "inject_s1_r0583.py"), "--readers", d, "--quiet"], capture_output=True, text=True)
    return r.returncode, (r.stdout + r.stderr).strip().split("\n")


def copy(top):
    """the scratch copy keeps the readers' layout: <top>/R0583_NEON_Paths/tests/target/ holds the two copies and a link to the base capture; <top>/R0581_Full_Height
    and <top>/R0582_Clean_Core2 are links to the repository's (read in place: the earlier readers, by the readers' own relative paths); returns the copies' dir"""
    to = os.path.join(top, "R0583_NEON_Paths", "tests", "target")
    os.makedirs(to, exist_ok=True)
    rel = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
    for r in ("R0581_Full_Height", "R0582_Clean_Core2"):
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
print("mutate_read_s1_r0583: M0 %s; %d mutants (%d pairs, %d of them killed by a case read otherwise than declared); %s"
      % ("PASS" if m0ok else "FAIL", len(M), pairs, strong, "every one killed, every pair by a case" if ok else "SOME SURVIVED, A PAIR NOT KILLED BY A CASE, OR M0 FAILED"))
sys.exit(0 if ok else 1)
PY
