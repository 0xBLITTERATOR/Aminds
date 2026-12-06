#!/usr/bin/env bash
#
# mutate_read_s1_r0581.sh - R0581 Gate 3 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)";
# specs/full_height.txt revision 3, 7.5, the reader's own mutants; R0580's mutate_read_s1_r0580.sh shape): each mutant is ONE edit (or one coherent pair) of a reader in a
# SCRATCH copy (read_s1_r0581.py or read_s1b_r0581.py; the repository's files are never edited); inject_s1_r0581.py is run on the copy (--readers) and the mutant must be
# KILLED - a case read otherwise than declared, a disagreement between the two readers, a crash, a differing constant, or the structural check. The unmutated copy must pass
# first. An anchor not found exactly once is an ERROR (exit 2), never a pass. Model in force: Opus 5.5.
# Spec 7.5's list, each in both readers (b): a threshold moved (-5,000 to -5,001; n 5 to 4; 365 to 125), row order swapped (4b before 4a; the grant after rule L), a key
# ignored, the leg's end changed, the first menu line taken as the last, the grammar loosened to the prefix, the granted height ignored, the two readers sharing a function,
# the base lead dropped from the print, the CONFIG-LINE hint dropped, the first-violated-window rule reversed, the FLIP-OFF stop removed; plus the readings Gate 3 declared.
# Gate 3 ROUND 2 (his "Q-1 (b) alleggerisci ... una seconda seduta lo legge"): S1-S7b, the sitting S2's rules (--s2) in both readers: the tag, the State of the Art
# block not applied, S2's four keys, a key ignored, row 7 not applied, a disk change told not judged, the command-line flag.
# Usage: bash mutate_read_s1_r0581.sh      exit 0 iff the identity passes and every mutant is killed
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
export MR_HERE="${HERE}"
exec python3 -I -B - <<'PY'
import os, shutil, subprocess, sys, tempfile
HERE = os.environ["MR_HERE"]
W = tempfile.mkdtemp(prefix="r0581_rmut.", dir=os.environ.get("TMPDIR"))
A, B = "read_s1_r0581.py", "read_s1b_r0581.py"
M = [
    ("R1", "the rule-L threshold moved (-5,000 -> -5,001)", A, [("LEAD_MIN = -5000\n", "LEAD_MIN = -5001\n")]),
    ("R1b", "read_s1b: the threshold moved", B, [("LIMIT_US = -5000\n", "LIMIT_US = -5001\n")]),
    ("R1c", "the threshold moved in the comparison only (< -> <=)", A, [("        if (lead is not None and lead < LEAD_MIN) or r != 100", "        if (lead is not None and lead <= LEAD_MIN) or r != 100")]),
    ("R2", "n 5 -> 4", A, [("TALL_W, TALL_H, N_BUF = 784, 572, 5\n", "TALL_W, TALL_H, N_BUF = 784, 572, 4\n")]),
    ("R2b", "read_s1b: n 5 -> 4 at the grant", B, [("        if n_read != 5:\n", "        if n_read != 4:\n")]),
    ("R3", "the leg's end 365 -> 125", A, [("LEG_END_S = 365\n", "LEG_END_S = 125\n")]),
    ("R3b", "read_s1b: the leg's end 365 -> 125", B, [("LEG_TO = 365\n", "LEG_TO = 125\n")]),
    ("R3c", "the leg's end changed (365 -> 370)", A, [("LEG_END_S = 365\n", "LEG_END_S = 370\n")]),
    ("R3d", "read_s1b: the leg's end changed (365 -> 360)", B, [("LEG_TO = 365\n", "LEG_TO = 360\n")]),
    ("R3e", "the leg's windows at 10, 120, 350 not required", A, [("    if lastT < LEG_END_S or any(x not in ts for x in LEG_NEED):\n", "    if lastT < LEG_END_S:\n")]),
    ("R3f", "read_s1b: the leg's windows not required", B, [("    if reach < LEG_TO or not all(x in have for x in MUST_HAVE):\n", "    if reach < LEG_TO:\n")]),
    ("R4", "row order swapped: 4b before 4a", A, [("        if nb != N_BUF:\n            return o, result(o, \"STOP\", \"TALL-BUT-N4\", n=nb, width=pb[\"width\"], height=pb[\"height\"])\n"
                                                 "        if pb[\"width\"] > TALL_W or pb[\"height\"] > TALL_H:\n",
                                                 "        if pb[\"width\"] <= TALL_W and pb[\"height\"] <= TALL_H and nb != N_BUF:\n"
                                                 "            return o, result(o, \"STOP\", \"TALL-BUT-N4\", n=nb, width=pb[\"width\"], height=pb[\"height\"])\n"
                                                 "        if pb[\"width\"] > TALL_W or pb[\"height\"] > TALL_H:\n")]),
    ("R4b", "read_s1b: 4b before 4a", B, [("        if n_read != 5:\n", "        if n_read != 5 and g[\"width\"] <= 784 and g[\"height\"] <= 572:\n")]),
    ("R5", "row order swapped: the grant read after rule L (TALL-BUT-N4 only when rule L held)", A,
     [("        if nb != N_BUF:\n            return o, result(o, \"STOP\", \"TALL-BUT-N4\"", "        if nb != N_BUF and False:\n            return o, result(o, \"STOP\", \"TALL-BUT-N4\""),
      ("    ts = [int(STATUS.match(l).group(1)) for _, l in leg]\n",
       "    if tall_form and nb != N_BUF:\n        return o, result(o, \"STOP\", \"TALL-BUT-N4\", n=nb, width=pb[\"width\"], height=pb[\"height\"])\n"
       "    ts = [int(STATUS.match(l).group(1)) for _, l in leg]\n")]),
    ("R5b", "read_s1b: the grant read after rule L", B,
     [("        if n_read != 5:\n            return say, verdict_line(say, \"STOP\", \"TALL-BUT-N4\"", "        if False:\n            return say, verdict_line(say, \"STOP\", \"TALL-BUT-N4\""),
      ("    have = {t for (_, t, _) in leg}\n",
       "    if is_tall and n_read != 5:\n        return say, verdict_line(say, \"STOP\", \"TALL-BUT-N4\", {\"n\": n_read, \"width\": g[\"width\"], \"height\": g[\"height\"]})\n"
       "    have = {t for (_, t, _) in leg}\n")]),
    ("R6", "a key ignored (lastline_notch_wrong)", A, [('                          ("lastline_notch_wrong", "yes", "NOTCH")):\n', '                          ):\n')]),
    ("R6b", "read_s1b: a key ignored (sota_bottom_as_told)", B, [('    if "sota_bottom_as_told" in decide and keys["sota_bottom_as_told"] == "no":\n', '    if False:\n')]),
    ("R6c", "a key ignored (tearing_seen)", A, [('("tearing_seen", "yes", "TEAR"),\n', '\n')]),
    ("R6d", "read_s1b: a key ignored (firmware_same)", B, [('    if keys["firmware_same"] == "no":\n', '    if False:\n')]),
    ("R7", "the first menu line taken as the last", A, [("    menu = next((i for i, l in enumerate(L) if l.startswith(MENU_OPEN)), len(L))\n",
                                                        "    menu = max([i for i, l in enumerate(L) if l.startswith(MENU_OPEN)] or [len(L)])\n")]),
    ("R7b", "read_s1b: the first menu line taken as the last", B, [('        if menu_idx is None and ln.startswith("[R0564] menu opened"):\n', '        if ln.startswith("[R0564] menu opened"):\n')]),
    ("R8", "the grammar loosened to the prefix", A, [("    pb = parse_boot(boots[0])\n    if pb is None:\n        return o, invalid(\"BOOT-LINE-GRAMMAR\")\n",
                                                     "    pb = parse_boot(boots[0])\n    if pb is None:\n        pb = parse_boot(PREFIX + \"784 x 572 (periods 186..969, lines 29..312 and 2 black lines; \" + _W_TALL.replace('\\\\', '') + \"; granted width=784, height=572, pitch=3136; in force: virt_h=3000, 5 buffers\")\n")]),
    ("R8b", "read_s1b: the grammar loosened (the rectangle not checked)", B, [('    if hdr not in RECT or not s[k + 2:].startswith(RECT[hdr] + ")"):\n        return None\n    s = s[k + 2 + len(RECT[hdr]) + 1:]\n',
                                                                          '    if hdr not in RECT:\n        return None\n    s = s[s.find(")") + 1:] if not s[k + 2:].startswith(RECT[hdr] + ")") else s[k + 2 + len(RECT[hdr]) + 1:]\n')]),
    ("R9", "the granted height ignored (the grant read as 572)", A, [('        d["width"], d["height"], d["pitch"] = int(gr.group(1)), int(gr.group(2)), int(gr.group(3))\n',
                                                                    '        d["width"], d["height"], d["pitch"] = int(gr.group(1)), 572, int(gr.group(3))\n')]),
    ("R9b", "read_s1b: the granted height ignored", B, [('    if is_tall and (g["width"] < 784 or g["height"] < 572):\n', '    if is_tall and g["width"] < 784:\n'),
                                                        ('        if g["width"] > 784 or g["height"] > 572:\n', '        if g["width"] > 784:\n')]),
    ("R10", "the two readers sharing a function (A imports B's parser)", A, [("import hashlib\n", "import hashlib\nfrom read_s1b_r0581 import take_boot as _tb  # noqa\n")]),
    ("R10b", "read_s1b: a function of the same name as A's (field)", B, [("def kv(tok, key):\n", "def field(tok, key):\n")]),
    ("R11", "the base lead dropped from the print", A, [('        return o, fin("FAIL RULE-L", "window t=%d; base lead=%s late=%s; structure %s" % (t, bl, bt, cck), t=t, lead=lead, late=late, ratio=r,\n                      base_lead=bl, base_late=bt)\n',
                                                        '        return o, fin("FAIL RULE-L", "window t=%d; structure %s" % (t, cck), t=t, lead=lead, late=late, ratio=r)\n')]),
    ("R11b", "read_s1b: the base lead dropped", B, [('            bl, bt = bw.get(t, (None, None))\n', '            bl, bt = None, None\n')]),
    ("R12", "the CONFIG-LINE hint dropped", A, [('            tcs += "; CONFIG-LINE-ABSENT-OR-NOT-HONOURED"\n', '            pass\n')]),
    ("R12b", "read_s1b: the CONFIG-LINE hint dropped", B, [('            why_full = why + "; CONFIG-LINE-ABSENT-OR-NOT-HONOURED"\n', '            why_full = why\n')]),
    ("R12c", "the CONFIG-LINE hint given whatever the height (m-R2-2 undone)", A, [('                and pb["tc"].get("t_height", TALL_H) == TALL_H):\n', '                ):\n')]),
    ("R12d", "read_s1b: the hint whatever the height", B, [('g["tdig"]["t_nbuf"] == 4 and g["tdig"].get("t_height") in (None, 572):', 'g["tdig"]["t_nbuf"] == 4:')]),
    ("R13", "the first-violated-window rule reversed (the last decides)", A, [("            first_bad = (t, lead, late, r)\n            break\n", "            first_bad = (t, lead, late, r)\n")]),
    ("R13b", "read_s1b: the last violated window decides", B, [("    for (i, t, ln) in leg:\n        le, la = lead_late(ln)\n", "    for (i, t, ln) in reversed(leg):\n        le, la = lead_late(ln)\n")]),
    ("R14", "the FLIP-OFF stop removed", A, [('    if pb["nbuf"] == 0:\n        return o, result(o, "STOP", "FLIP-OFF", nbuf=0)\n', '')]),
    ("R14b", "read_s1b: the FLIP-OFF stop removed", B, [('    if g["nbuf"] == 0:\n        return say, verdict_line(say, "STOP", "FLIP-OFF", {"nbuf": 0})\n', '')]),
    # the readings Gate 3 declared
    ("R15", "MALFORMED not checked", A, [('    if pb["nbuf"] != 0 and pb["nbuf"] != min(N_BUF, pb["virt_h"] // max(pb["height"], 1)):\n', '    if False:\n')]),
    ("R15b", "read_s1b: MALFORMED not checked", B, [('        if g["nbuf"] != (q if q < 5 else 5):\n', '        if False:\n')]),
    ("R16", "SHORT-HEIGHT read as TALL-UNDERGRANT (GEOMETRY dropped for the UNDERGRANT form with a height)", A, [('            tcs = "GEOMETRY"\n', '            pass\n')]),
    ("R16b", "read_s1b: geom_tall 3 read as TALL-UNDERGRANT", B, [('        elif g["tall"] == "short":\n            why = "GEOMETRY"\n', '        elif g["tall"] == "short":\n            why = "TALL-UNDERGRANT"\n')]),
    ("R17", "a base with another sha256 accepted", A, [('    if hashlib.sha256(raw).hexdigest() != BASE_SHA:\n', '    if False:\n')]),
    ("R17b", "read_s1b: the base absent read as a pass", B, [('    if bw is None:\n        return say, end("BASE-ABSENT"', '    if False:\n        return say, end("BASE-ABSENT"')]),
    ("R18", "the base read past its first leg (the menu ignored: the last occurrence of each t)", A, [("        if l.startswith(MENU_OPEN):\n            break\n", "        if False:\n            break\n")]),
    ("R18b", "read_s1b: the base past its first leg", B, [('        if ln.startswith("[R0564] menu opened"):\n            return out, None\n', '')]),
    ("R19", "the narrow tall form read as TALL (F-2 undone)", A, [('    tall_form = pb["form"] == "WIDE" and pb["hdr_h"] == TALL_H and pb["tall_cause"] is None\n',
                                                              '    tall_form = pb["hdr_h"] == TALL_H and pb["tall_cause"] is None\n')]),
    ("R19b", "read_s1b: the narrow tall form read as TALL", B, [('    is_tall = g["form"] == "WIDE" and g["hdr_h"] == 572 and g["tall"] is None\n', '    is_tall = g["hdr_h"] == 572 and g["tall"] is None\n')]),
    ("R20", "the old prefix accepted as the boot line", A, [('        if mo and mo.group(1) != "R0581":\n', '        if mo and mo.group(1) not in ("R0581", "R0579", "R0580"):\n')]),
    ("R20b", "read_s1b: another release's line not refused", B, [('    if other_area is not None and other_area != "R0581":\n', '    if False:\n')]),
    ("R21", "the TALL-PADDED report silently a PASS (carried dropped)", A, [('            carried = "REPORTED TALL-PADDED"\n', '            carried = None\n')]),
    ("R21b", "read_s1b: the height keys decisive under NOT TALLER", B, [('"fell": ["menu_centred_as_told"]}', '"fell": STATEMENT_KEYS[:4]}')]),
    ("R22", "the drain rule dropped", A, [("    if cut_rec or not idle:\n", "    if cut_rec:\n")]),
    ("R22b", "read_s1b: ORDER's inserted line not required", B, [("    if loaded is None or inserted is None or rewound is None:\n", "    if loaded is None or rewound is None:\n")]),
    ("R23", "SOTA_STOP_S 120 -> 100", A, [("SOTA_STOP_S = 120 ", "SOTA_STOP_S = 100 ")]),
    ("R23b", "read_s1b: the scene's end 120 -> 125", B, [("SCENE_END = 120\n", "SCENE_END = 125\n")]),
    # Gate 3 ROUND 2: the sitting S2's rules (--s2; round2_design.txt section 6), each in both readers
    ("S1", "S2: the tag not checked (S1's image accepted under --s2)", A, [("    if tag != (S2_TAG if s2 else TAG):\n", "    if tag not in (S2_TAG, TAG):\n")]),
    ("S1b", "read_s1b S2: any tag under --s2", B, [("    if tag != {False: WANT_TAG, True: S2_WANT_TAG}[bool(s2)]:\n", "    if tag != WANT_TAG and not s2:\n")]),
    ("S2", "S2: ORDER and LAST-SCENE still applied", A, [("    if s2:\n        if names:", "    if False:\n        if names:")]),
    ("S2b", "read_s1b S2: the State of the Art block still looked for", B, [("    while not s2:", "    while True:")]),
    ("S3", "S2: S1's eight keys wanted", A, [("read_statement(statement, S2_KEYS if s2 else KEYS)", "read_statement(statement, KEYS)")]),
    ("S3b", "read_s1b S2: S1's eight keys wanted", B, [("statement(stmt, S2_STATEMENT_KEYS if s2 else None)", "statement(stmt, None)")]),
    ("S4", "S2: a health key ignored (firmware_same dropped from S2's keys)", A, [('S2_KEYS = ("tearing_seen", "picture_sound_usual", "stutter_or_flashing_seen", "firmware_same")',
                                                                              'S2_KEYS = ("tearing_seen", "picture_sound_usual", "stutter_or_flashing_seen")')]),
    ("S4b", "read_s1b S2: a health key ignored", B, [("S2_STATEMENT_KEYS = STATEMENT_KEYS[4:]", "S2_STATEMENT_KEYS = STATEMENT_KEYS[4:7]")]),
    ("S5", "S2: the picture keys decisive (row 7 applied)", A, [("    carried, decisive = None, (set() if s2 else set(PICTURE_KEYS))\n", "    carried, decisive = None, set(PICTURE_KEYS)\n")]),
    ("S5b", "read_s1b S2: the picture checks made", B, [("    decide = [] if s2 else {", "    decide = {")]),
    ("S6", "S2: a disk change judged (ORDER)", A, [("        if names:   #", "        if names:\n            return o, invalid(\"ORDER\", chosen=len(names))\n        if names:   #")]),
    ("S6b", "read_s1b S2: a disk change judged", B, [("    if s2 and req_idx:\n", "    if s2 and req_idx:\n        return say, bad(\"ORDER\", {\"chosen\": len(req_idx)})\n")]),
    ("S7", "S2: --s2 dropped on the command line", A, [('opts.get("--base", BASE_LOG), "--s2" in opts)', 'opts.get("--base", BASE_LOG), False)')]),
    ("S7b", "read_s1b S2: --s2 dropped on the command line", B, [('        elif a == "--s2":\n            s2 = True\n', '        elif a == "--s2":\n            s2 = False\n')]),
]


def run(d):
    r = subprocess.run([sys.executable, "-I", "-B", os.path.join(HERE, "inject_s1_r0581.py"), "--readers", d, "--quiet"], capture_output=True, text=True)
    return r.returncode, (r.stdout + r.stderr).strip().split("\n")


def copy(to):
    os.makedirs(to, exist_ok=True)
    for f in (A, B):
        shutil.copy(os.path.join(HERE, f), os.path.join(to, f))


ok = True
d0 = os.path.join(W, "M0")
copy(d0)
rc, out = run(d0)
print("M0 identity (the unmutated copies): %s - %s" % ("PASS" if rc == 0 else "FAIL", out[-1]))
m0ok = rc == 0
ok &= m0ok
for mid, what, f, edits in M:
    d = os.path.join(W, mid)
    copy(d)
    p = os.path.join(d, f)
    s = open(p).read()
    for a, b in edits:
        if s.count(a) != 1:
            print("ERROR %s: anchor found %d times: %r" % (mid, s.count(a), a[:70]))
            shutil.rmtree(W)
            sys.exit(2)
        s = s.replace(a, b)
    open(p, "w").write(s)
    rc, out = run(d)
    fl = [l.strip() for l in out if "[FAIL]" in l]
    killed = rc != 0
    print("%s %s: %s - %s" % (mid, what, "KILLED" if killed else "SURVIVED", (fl[0][:150] if fl else out[-1][:150])))
    ok &= killed
shutil.rmtree(W)
print("mutate_read_s1_r0581: M0 %s; %d mutants; %s" % ("PASS" if m0ok else "FAIL", len(M), "every one killed" if ok else "SOME SURVIVED OR M0 FAILED"))
sys.exit(0 if ok else 1)
PY
