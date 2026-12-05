#!/usr/bin/env bash
# R0580 (specs/right_edge.txt section 7, the mutants; ADR-0037 A3, ADR-0038 A1, ADR-0054 A2, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)").
# Each RMnn is a text substitution on the REAL source in a scratch copy, asserted to apply exactly once (a mutant that does not apply is a FAIL of this
# script, never a silent skip); the test the specification names is then built against the mutant and run, and the mutant is KILLED when that test
# exits non-zero AND prints the named failure ("[FAIL] *** <tag>" for T-WIN, a [FAIL] line for T-QUIET-EQ, T-DIFF, T-TEXT and T-LAYOUT). M0, the
# unmutated copy, must pass every test the table uses. RM36/RM37 (T-GOLD) tamper with a goldens_r0580.sh run directory instead (given as $3; skipped,
# and said so, without it); RM38 (T-COUPLE) and RM-ORACLE (T-ORACLE) live with their recipes (after the rebase; oracle_r0580.sh), not here.
# Usage: mutate_right_edge.sh <build-dir: libaminds_machine.a, libaminds_reference.a, test_right_edge> <scratch-dir> [goldens runs dir]
set -u
B="$(cd "${1:?build dir}" && pwd)"; S="${2:?scratch dir}"; mkdir -p "$S"; S="$(cd "$S" && pwd)"; GR="${3:-}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
export TMPDIR="${TMPDIR:-/home/francesco/aminds-build/tmp}"
exec python3 -I - "$ROOT" "$B" "$S" "$HERE" "$GR" <<'PYEOF'
import sys, os, subprocess, shutil, re
ROOT, B, S, HERE, GR = sys.argv[1:6]
M = 'src/machine/am_denise.c'; R = 'reference/src/machine/am_chipset.c'; H = 'include/aminds/am_denise.h'
CC = ['gcc', '-std=c17', '-O2', '-Wall', '-Wextra', '-Werror']
def sub1(s, a, b, want=1):
    # want: how many times the text must occur (1 everywhere but RM35, whose header holds the member in BOTH layouts, TA-20)
    n = s.count(a)
    if n != want: raise SystemExit('  [FAIL] a mutant text does not apply exactly %d time(s) (%d): %r' % (want, n, a[:90]))
    return s.replace(a, b)
ROT = '        den->den_vprev = den->den_vlast;\n    }\n'
# [REVISION 5.3, Gate 3 round 2 (RE-L.5, the window's span): step 4's statements now sit inside den_tick's per-pair loop ("for (q = 0u; q < 4u;
#  q += 2u) {", in the else-branch of "if (hpos < *ws_until)"), at the same twelve spaces as round 1's per-period loop, so VSEL, INW, HS, HP and
#  CLR are round 1's text; CNT is the same text four spaces deeper; LATCH is the latch where it now stands (in the else-branch, before win_pair's
#  reset). Where a mutant's meaning covers every period (RM03, RM04, RM11, RM14, RM15, RM19, RM47), its counterpart in the span form (KOFF, the
#  period loop's counter; VNEXT and WSP, the next span's vertical half and window) is mutated with it, so the semantic mutant is the same one;
#  where the span cannot see it (a match, a clear: none falls inside a span) the text on the event path is the whole mutant. RM39 is the one
#  mutant the pair form makes EQUIVALENT in behaviour: c at an odd q is read by nobody - step 4 runs for q = 0 and q = 2 only, where q >= 1 and
#  q >= 2 agree, and den_sprites' comparator runs on even q only (its STEP 1) - so RM39 keeps its step-4 text and is killed by T-TEXT (2), the
#  step-4 text equal to the Reference's (kind 'text'; argued in gate3_round2_notes.txt section 4). RM10 adds a match at c = 2 (hpos 1), a clock
#  the span does not know as an event: its meaning in the span form includes that clock in the span's bound (EHS), else the span hides it. RM20
#  keeps c's computation alive with "(void)c;" (c's one reader in the period loop is the sprite match, and -Werror refuses a set-but-unused c).
#  RM49..RM64 are the span's own.]
# [F-R2-9, Gate 3 round 2, 2026-12-05: the span is two scalar words (ws_until, ws_pair), not a struct den_wspan_t ws, because R0524's
#  observation check (row 7, R2) admits no receiver ws in am_denise.c; WSP, SEL, BORN and the texts of RM11, RM47, RM59, RM60, RM61 and RM63 now
#  read "*ws_pair", "*ws_until" and "unsigned ws_until = 0u, ws_pair = 0u;" - the same mutants. Was: "ws->pair", "ws->until", "den_wspan_t ws = { 0u, 0u };".]
VSEL = '            vert = (p < AM_DEN_PICTURE_END_P) ? (int)den->den_vprev : vertical_open;\n'
INW = '            in_window = (vert && den->den_hdiw != 0u && den->den_pgate != 0u);\n'
HS = '            if (c == hstart) {\n                den->den_hdiw = 1u;\n                den->den_pgate = 1u;\n            }\n'
HP = '            if (c == hstop) {\n                den->den_hdiw = 0u;\n            }\n'
CLR = '            if (p == AM_DEN_PICTURE_END_P && (q & 1u) == 0u) {\n                den->den_pgate = 0u;\n            }\n'
CNT = '            c = (hpos == 0u) ? (uint16_t)(454u + ((q >= 2u) ? 1u : 0u)) : p;\n'
KOFF = '    koff = (hpos == 0u) ? 454u : 0u;'
PCNT = '        c = (uint16_t)(p + koff);\n'
PBIT = '        in_window = (int)((win_pair >> (q >> 1)) & 1u);\n'
VNEXT = '            vnext = (2u * h1 < AM_DEN_PICTURE_END_P) ? (int)den->den_vprev : vertical_open;\n'
WSP = '            *ws_pair = (vnext && den->den_hdiw != 0u && den->den_pgate != 0u) ? 3u : 0u;\n'
SEL = '    if (hpos < *ws_until) {\n'
BORN = '    unsigned ws_until = 0u, ws_pair = 0u;'
EHS = '            x = (unsigned)(hstart >> 1);\n            if (x >= h1 && x < e) e = x;\n'
EHP = '            x = (unsigned)(hstop >> 1);\n            if (x >= h1 && x < e) e = x;\n'
EB = '            x = (unsigned)(AM_DEN_PICTURE_END_P >> 1);\n            if (x >= h1 && x < e) e = x;\n'
RST = '    den->den_hdiw = 0u; den->den_vlast = 0u; den->den_vprev = 0u; den->den_pgate = 0u;\n'
LATCH = '        den->den_vlast = (uint8_t)vertical_open;\n        win_pair = 0u;\n'
QEND = '    den->den_hdiw = hdiw;\n    den->den_pgate = pgate;\n    den->den_vlast = (uint8_t)vertical_open;\n'
E1 = '        if (hfirst) { hdiw = 1u; pgate = 1u; } else { pgate = 0u; }\n'
E2 = '        if (hfirst) { pgate = 0u; } else { hdiw = 1u; pgate = 1u; }\n'
LOOPEND = '        den_emit(den, merged, code, present, rgb);\n    }\n'
# (id, file, [(old, new), ...], test, tag) - test: win (T-WIN, machine), quiet (T-QUIET-EQ, machine), diff (T-DIFF, the Reference mutated),
# text (T-TEXT/T-SPELL), layout (T-LAYOUT); tag: the "*** <tag>" T-WIN prints on the killing assertion
T = [
 ('RM01', M, [(HS, HS.replace('c == hstart', 'c == hstart + 1u'))], 'win', 'W1'),
 ('RM02', M, [(HP, HP.replace('c == hstop', 'c == hstop + 1u'))], 'win', 'W1'),
 ('RM03', M, [(CNT, CNT.replace('454u', '453u')), (KOFF, KOFF.replace('454u', '453u'))], 'win', 'W2'),
 ('RM04', M, [(CNT, '            c = p;\n'), (KOFF, '    koff = 0u;')], 'win', 'W2'),
 ('RM05', M, [(HP, HP.replace('c == hstop', 'p == hstop'))], 'win', 'W2'),
 ('RM06', M, [(HP, HP.replace('c == hstop', 'c == hstop || (hpos == 0u && hstop > 455u)'))], 'win', 'W3'),
 ('RM07', M, [(HP, HP.replace('c == hstop', 'c == ((hstop > 455u) ? 455u : hstop)'))], 'win', 'W3'),
 ('RM08', M, [(ROT, '        den->den_vprev = den->den_vlast; den->den_hdiw = 0u;\n    }\n')], 'win', 'W3'),
 ('RM09', M, [(HS, HS.replace('c == hstart', 'c >= hstart'))], 'win', 'W4'),
 ('RM10', M, [(HS, HS.replace('c == hstart', 'c == hstart || (hstart < 2u && c == 2u)')),
             (EHS, EHS + '            if (hstart < 2u && 1u >= h1 && 1u < e) e = 1u;\n')], 'win', 'W4'),   # round 2: the extra match's clock (c = 2, hpos 1) is an event the span must stop at
 ('RM11', M, [(INW, '            in_window = (vert && p >= hstart && p < hstop);\n'),
             (WSP, '            *ws_pair = (vnext && 2u * h1 >= (unsigned)hstart && 2u * h1 < (unsigned)hstop) ? 3u : 0u;\n')], 'win', 'W5'),
 ('RM12', M, [(RST, RST.replace('den->den_hdiw = 0u', 'den->den_hdiw = 1u'))], 'win', 'W6'),
 ('RM13', M, [(RST, RST.replace(' den->den_vprev = 0u;', ''))], 'win', 'W6'),
 ('RM14', M, [(VSEL, '            vert = vertical_open;\n'), (VNEXT, '            vnext = vertical_open;\n')], 'win', 'W7'),
 ('RM15', M, [(VSEL, VSEL.replace('(p < AM_DEN_PICTURE_END_P)', '(hpos == 0u)')), (VNEXT, VNEXT.replace('(2u * h1 < AM_DEN_PICTURE_END_P)', '(h1 == 0u)'))], 'win', 'W7'),
 ('RM16', M, [(VSEL, VSEL.replace('p < AM_DEN_PICTURE_END_P', 'p <= AM_DEN_PICTURE_END_P'))], 'win', 'W7'),
 ('RM17', M, [(ROT, '        { uint16_t hs_, hp_; int vo_; den_window(den, (vpos == 0u) ? 312u : vpos - 1u, &hs_, &hp_, &vo_); den->den_vprev = (uint8_t)vo_; }\n    }\n')], 'win', 'W7'),
 ('RM18', M, [(ROT, '    }\n'), (LATCH, '        den->den_vlast = (uint8_t)vertical_open;\n        if (hpos == 0u) { den->den_vprev = den->den_vlast; }\n        win_pair = 0u;\n')], 'win', 'W7'),
 ('RM19', M, [(VSEL, VSEL.replace('(p < AM_DEN_PICTURE_END_P)', '(hpos < AM_DEN_PICTURE_END_P)')), (VNEXT, VNEXT.replace('(2u * h1 < AM_DEN_PICTURE_END_P)', '(h1 < AM_DEN_PICTURE_END_P)'))], 'win', 'W7'),
 ('RM20', M, [('merged = den_sprites(den, q, c, in_window,', '(void)c; merged = den_sprites(den, q, p, in_window,')], 'win', 'W8'),   # round 2: c's only reader here is the sprite match
 ('RM21', M, [('        den_collide(den, code, present, in_window);\n', '        den_collide(den, code, present, 1);\n')], 'win', 'W9'),
 ('RM22', M, [(RST, '    den->den_hdiw = 1u; den->den_vlast = 1u; den->den_vprev = 1u; den->den_pgate = 1u;\n')], 'win', 'W9'),
 ('RM23', M, [(ROT, '        den->den_vprev = den->den_vlast; memset(den->den_sr, 0, sizeof den->den_sr);\n    }\n')], 'win', 'W10'),
 # [TA-19, 2026-12-05: the first text lengthened den_done_units, which no reader of T-WIN's path reads (rows come from the replay ring's
 #  row->units); it SURVIVED. The row the test reads is lengthened instead, in the layout T-WIN builds (no AM_CORES)]
 ('RM24', M, [('        am_den_row_t *row = &den->ring[den->ring_w % AM_DEN_RING];\n        row->units = den->den_units;', '        am_den_row_t *row = &den->ring[den->ring_w % AM_DEN_RING];\n        row->units = (uint16_t)(den->den_units + 4u);')], 'win', 'W11'),
 ('RM25', M, [(E1, E1.replace('{ hdiw = 1u; pgate = 1u; }', '{ }')), (E2, E2.replace('{ hdiw = 1u; pgate = 1u; }', '{ }'))], 'quiet', None),
 ('RM26', M, [('        hdiw = 0u;\n        cur = hstop;\n', '        cur = hstop;\n')], 'quiet', None),
 ('RM27', M, [(QEND, QEND + '    any_in = (vertical_open && lo < hstop && hi > hstart) ? 1u : 0u;\n')], 'quiet', None),
 ('RM28', M, [(QEND, '    den->den_hdiw = hdiw;\n    den->den_pgate = pgate;\n')], 'quiet', None),
 ('RM29', M, [(E1, E1.replace('else { pgate = 0u; }', 'else { }')), (E2, E2.replace('if (hfirst) { pgate = 0u; }', 'if (hfirst) { }'))], 'quiet', None),
 ('RM30', M, [('    hfirst = ((unsigned)hstart < AM_DEN_PICTURE_END_P);\n', '    hfirst = ((unsigned)hstart > AM_DEN_PICTURE_END_P);\n')], 'quiet', None),
 ('RM31', R, [('        if (c == hstop) {\n            chipset->den_hdiw = 0u;\n', '        if (c == hstop + ((vpos == 120u && hstop < 454u) ? 1u : 0u)) {\n            chipset->den_hdiw = 0u;\n')], 'diff', None),
 ('RM32', M, [(VSEL, VSEL.replace('(p < AM_DEN_PICTURE_END_P)', '(p < 15u)'))], 'text', None),
 ('RM33', M, [(LATCH, '        win_pair = 0u;\n')], 'text', None),
 ('RM34', M, [(ROT, '    }\n'), (LOOPEND, LOOPEND + '    if (hpos == 0u) { den->den_vprev = den->den_vlast; }\n')], 'text', None),
 # [TA-20, 2026-12-05: am_denise.h holds den_dl in BOTH layouts (plain and AM_CORES) with the same text; the first run stopped on "applies 2 times".
 #  T-LAYOUT builds both, so the field is inserted in both. TA-21: ONE byte was absorbed by the alignment padding before den_dl (the second run:
 #  every checked offset unchanged, SURVIVED); the spec's mutant "shifts offsets", so the inserted field is 64 bytes, more than any padding]
 ('RM35', H, [('    am_den_dl_t den_dl;          /* R0551', '    uint8_t  r0580_rm35[64];\n    am_den_dl_t den_dl;          /* R0551', 2)], 'layout', None),
 ('RM39', M, [(CNT, CNT.replace('(q >= 2u)', '(q >= 1u)'))], 'text', None),   # round 2: EQUIVALENT in behaviour (the header above); killed by T-TEXT (2)
 ('RM40', M, [(VSEL, VSEL.replace('(p < AM_DEN_PICTURE_END_P)', '(c < AM_DEN_PICTURE_END_P)'))], 'win', 'W7'),
 ('RM41', R, [('    chipset->den_hdiw = 0u;\n    chipset->den_vlast = 0u;\n', '    chipset->den_vlast = 0u;\n')], 'diff', None),
 ('RM42', M, [(CLR, CLR.replace('p == AM_DEN_PICTURE_END_P && (q & 1u) == 0u', 'hpos == 0u && q == 0u'))], 'win', 'W13'),
 ('RM43', M, [(' no call site is added */\n    den->den_pgate = 1u;\n', ' no call site is added */\n')], 'win', 'W13'),
 ('RM44', M, [(HS, '        if (c == hstart) {\n            den->den_hdiw = 1u;\n        }\n')], 'win', 'W1'),
 ('RM45', M, [(CLR + HS, HS + CLR)], 'win', 'W13'),
 ('RM46', M, [('    return (a < b && vert && hdiw != 0u && pgate != 0u) ? 1u : 0u;\n', '    (void)pgate; return (a < b && vert && hdiw != 0u) ? 1u : 0u;\n')], 'quiet', None),
 ('RM47', M, [(INW, '            in_window = (vert && den->den_hdiw != 0u);\n'), (WSP, '            *ws_pair = (vnext && den->den_hdiw != 0u) ? 3u : 0u;\n')], 'win', 'W13'),
 ('RM48', M, [(RST, RST.replace(' den->den_pgate = 0u;', ''))], 'win', 'W13'),
 # REVISION 5.3 (Gate 3 round 2, RE-L.5): the window span's own mutants, each killed by T-STEP-EQ (kind 'step', --quick, B = 15), T-REPLAY-EQ
 # (kind 'replay', --quick, B = 15: what only den_replay_range and a reset of the RESET instruction reach) or T-TEXT (a form with the same behaviour)
 ('RM49', M, [('den->diwstrt = e->value; *ws_until = 0u; break;', 'den->diwstrt = e->value; break;')], 'step', None),        # a DIWSTRT write does not end the span
 ('RM50', M, [('den->diwstop = e->value; *ws_until = 0u; break;', 'den->diwstop = e->value; break;')], 'step', None),        # a DIWSTOP write does not end the span
 ('RM51', M, [('if (den->den_pgate == 0u) *ws_until = 0u; den_load_words', 'den_load_words')], 'step', None),                # a BPL1DAT write with the gate closed does not end it
 ('RM52', M, [('        if (den->den_pgate == 0u) *ws_until = 0u;   /* R0580 round 2: the load opens the gate */\n', '')], 'step', None),   # nor a landing
 ('RM53', M, [('    case AM_DEN_KIND_RESET_MACHINE:\n        *ws_until = 0u;   /* R0580 round 2 */\n', '    case AM_DEN_KIND_RESET_MACHINE:\n')], 'step', None),   # nor the machine's reset
 ('RM54', M, [('    case AM_DEN_KIND_RESET_INSTR:\n        *ws_until = 0u;   /* R0580 round 2 */\n', '    case AM_DEN_KIND_RESET_INSTR:\n')], 'replay', None),   # nor the RESET instruction's
 ('RM55', M, [(EHS, '')], 'step', None),                                                                                    # the span runs past HSTART's clock
 ('RM56', M, [(EHP, '')], 'step', None),                                                                                    # past HSTOP's clock
 ('RM57', M, [(EB, '')], 'step', None),                                                                                     # past AM_DEN_PICTURE_END_P's clock
 ('RM58', M, [(VNEXT, VNEXT.replace('(2u * h1 <', '(2u * hpos <'))], 'step', None),                                        # the span's vertical half on hpos's side, not hpos + 1's
 ('RM59', M, [(WSP, '            *ws_pair = (vnext && den->den_hdiw != 0u) ? 3u : 0u;\n')], 'step', None),                # the span's window without the gate
 ('RM60', M, [(WSP, '            *ws_pair = (vnext && den->den_pgate != 0u) ? 3u : 0u;\n')], 'step', None),               # without the flip-flop
 ('RM61', M, [(SEL, '    if (hpos <= *ws_until) {\n')], 'step', None),                                                   # the span covers the event clock it ends at
 ('RM62', M, [(PBIT, '        in_window = (int)((win_pair >> (q & 1u)) & 1u);\n')], 'step', None),                        # a period reads the other pair's bit
 ('RM63', M, [(BORN, '    static unsigned ws_until = 0u, ws_pair = 0u;')], 'replay', None),                                          # the span outlives its range (not born invalid)
 ('RM64', M, [(SEL, '    if (0) {\n')], 'text', None),                                                                     # the span bypassed (step 4 at every clock: the same behaviour, so only T-TEXT (2b) sees it)
]
def prep(d, f, subs):
    if os.path.exists(d): shutil.rmtree(d)
    os.makedirs(d)
    for top in ('src', 'include', 'reference', 'tests'):
        os.makedirs(os.path.join(d, top), exist_ok=True)
    shutil.copytree(os.path.join(ROOT, 'src', 'machine'), os.path.join(d, 'src', 'machine'))
    # [TA-18, 2026-12-05, Gate 3: the first run's M0 text FAILED because T-TEXT (10) runs check_display_window_spelling.sh on the copy, and that check
    #  reads src/hal/rpi4 and R0564's pinned header, which the copy did not hold; both are now copied, unmutated]
    shutil.copytree(os.path.join(ROOT, 'src', 'hal'), os.path.join(d, 'src', 'hal'))
    os.makedirs(os.path.join(d, 'releases', 'R0564_Disk_Menu', 'tests', 'host', 'ref'), exist_ok=True)
    shutil.copy(os.path.join(ROOT, 'releases', 'R0564_Disk_Menu', 'tests', 'host', 'ref', 'am_fb_rpi4_base.h'), os.path.join(d, 'releases', 'R0564_Disk_Menu', 'tests', 'host', 'ref'))
    shutil.copytree(os.path.join(ROOT, 'include'), os.path.join(d, 'include'), dirs_exist_ok=True)
    shutil.copytree(os.path.join(ROOT, 'reference', 'src'), os.path.join(d, 'reference', 'src'))
    shutil.copytree(os.path.join(ROOT, 'reference', 'include'), os.path.join(d, 'reference', 'include'))
    shutil.copy(os.path.join(ROOT, 'tests', 'check_display_window_spelling.sh'), os.path.join(d, 'tests'))
    if f:
        p = os.path.join(d, f); s = open(p).read()
        for sb in subs: s = sub1(s, *sb)
        open(p, 'w').write(s)
def sh(cmd, log):
    with open(log, 'w') as fo:
        return subprocess.call(cmd, stdout=fo, stderr=subprocess.STDOUT)
def run_test(d, kind, log):
    W = os.path.join(HERE, 'test_right_edge.c')
    if kind == 'win':
        if sh(CC + ['-I', d + '/include', W, d + '/' + M, B + '/libaminds_machine.a', '-o', d + '/tre'], log + '.cc') != 0: return None
        return sh([d + '/tre'], log)
    if kind == 'quiet':
        if sh(CC + ['-I', d + '/src/machine', '-I', d + '/include', os.path.join(HERE, 'test_right_edge_quiet.c'), '-o', d + '/q'], log + '.cc') != 0: return None
        return sh([d + '/q'], log)
    if kind == 'diff':
        if sh(CC + ['-Wframe-larger-than=4500000', '-DR0580_TREE_REFERENCE', '-I', d + '/reference/include', W, d + '/' + R, B + '/libaminds_reference.a', '-o', d + '/trr'], log + '.cc') != 0: return None
        return sh(['bash', os.path.join(HERE, 'run_right_edge_diff.sh'), B + '/test_right_edge', d + '/trr'], log)
    if kind == 'text':
        return sh(['bash', os.path.join(HERE, 'check_right_edge_text.sh'), d], log)
    if kind == 'step':   # REVISION 5.3 (round 2): T-STEP-EQ, --quick (every hpos, HSTART and entry state; part B's lines)
        if sh(CC + ['-I', d + '/src/machine', '-I', d + '/include', os.path.join(HERE, 'test_right_edge_step.c'), '-o', d + '/st'], log + '.cc') != 0: return None
        return sh([d + '/st'], log)
    if kind == 'replay':   # REVISION 5.3 (round 2): T-REPLAY-EQ, --quick
        if sh(CC + ['-I', d + '/src/machine', '-I', d + '/include', os.path.join(HERE, 'test_right_edge_replay.c'), '-o', d + '/rp'], log + '.cc') != 0: return None
        return sh([d + '/rp'], log)
    if kind == 'layout':
        rc = 0
        for extra in ([], ['-DAM_CORES']):
            if sh(CC + extra + ['-I', d + '/include', os.path.join(HERE, 'test_right_edge_layout.c'), '-o', d + '/lay'], log + '.cc') != 0: return None
            rc |= sh([d + '/lay'], log + ('.cores' if extra else ''))
        if rc: open(log, 'a').write(open(log + '.cores').read() if os.path.exists(log + '.cores') else '')
        return rc
# G3-F8 (2026-12-05, returned to him): four mutants are killed by T-WIN through a case OTHER than the one spec section 7 names, and the named case
# cannot see them by construction: RM16 and RM19 (W7) because the gate (revision 3, C-DN16) clears at p = B, so the periods they move are out of
# window in W7's program whatever the vertical half says; RM21 (W9) because outside the window the playfield code is 0, so W9's sprite-PLAYFIELD
# overlap cannot collide either way (the sprite-sprite cases of W1 and W13 (1) see it); RM22 (W9) because the test asserts "CLXDAT after reset"
# in W6, where spec W6 also writes it. Each is printed with the case that killed it, as "KILLED BY <case>, NOT THE NAMED <tag> (G3-F8)".
OTHER = {'RM16': ('W1',), 'RM19': ('W1', 'W13'), 'RM21': ('W1', 'W6', 'W13'), 'RM22': ('W6', 'W13')}
def killed(rc, kind, tag, log, mid=None):
    if rc is None: return False, 'did not compile (an uncompilable mutant is not a kill)'
    out = open(log).read()
    if rc == 0: return False, 'the test passed'
    if kind == 'win':
        hit = re.search(r'\[FAIL\] \*\*\* %s[ :(]' % re.escape(tag), out)
        if hit is None and mid in OTHER:
            by = [t for t in OTHER[mid] if re.search(r'\[FAIL\] \*\*\* %s[ :(]' % re.escape(t), out)]
            if by: return True, 'exit %d, KILLED BY %s, NOT THE NAMED %s (G3-F8)' % (rc, '+'.join(by), tag)
        return hit is not None, 'exit %d, %s' % (rc, 'the named assertion failed' if hit else 'but not the named assertion (%s)' % tag)
    return '[FAIL]' in out, 'exit %d' % rc
fails = 0
print('=== R0580 mutate_right_edge.sh: %d mutants (RM01-RM35, RM39-RM48, RM49-RM64 of revision 5.3) + RM36/RM37 on a goldens run; RM38 and RM-ORACLE with their recipes ===' % len(T))
# M0: the unmutated copy passes every kind
d = os.path.join(S, 'M0'); prep(d, None, [])
for kind in ('win', 'quiet', 'diff', 'text', 'layout', 'step', 'replay'):
    rc = run_test(d, kind, os.path.join(S, 'M0.%s.log' % kind))
    print('  [%s] M0 %s: the unmutated copy %s' % ('PASS' if rc == 0 else 'FAIL', kind, 'passes' if rc == 0 else 'FAILS (rc %s)' % rc))
    if rc != 0: fails += 1
for mid, f, subs, kind, tag in T:
    d = os.path.join(S, mid)
    try:
        prep(d, f, subs)
    except SystemExit as e:
        print('  [FAIL] %s: %s' % (mid, e)); fails += 1; continue
    log = os.path.join(S, mid + '.log')
    rc = run_test(d, kind, log)
    k, why = killed(rc, kind, tag, log, mid)
    print('  [%s] %s (%s%s): %s (%s)' % ('PASS' if k else 'FAIL', mid, kind, (' ' + tag) if tag else '', 'KILLED' if k else 'SURVIVED', why))
    if not k: fails += 1
    else: shutil.rmtree(d)
# RM36, RM37: T-GOLD on a copy of a goldens_r0580.sh run directory
if GR and os.path.isdir(GR):
    for mid in ('RM36', 'RM37'):
        d = os.path.join(S, mid + '_runs')
        if os.path.exists(d): shutil.rmtree(d)
        shutil.copytree(GR, d)
        if mid == 'RM36':   # the regenerated golden taken from a probe, not the Reference: Gate 2's mode-1 run (revision 2's candidate rule) stands in for it
            g2 = os.environ.get('R0580_G2OUT', '/home/francesco/aminds-build/r0580-g2r1/out')
            src = open(os.path.join(g2, 'state_of_the_art.m1.txt')).read()
            open(os.path.join(d, 'clean.state_of_the_art', 'manifest'), 'w').write(src)
        else:               # a golden row changed at period 64 or later: band M of one field of B15 rewritten
            p = os.path.join(d, 'B15.state_of_the_art', 'fh'); L = open(p).read().split('\n')
            x = L[500].split(); x[3] = '%016x' % (int(x[3], 16) ^ 1); L[500] = ' '.join(x); open(p, 'w').write('\n'.join(L))
        g2 = os.environ.get('R0580_G2OUT', '/home/francesco/aminds-build/r0580-g2r1/out')
        rc = sh(['python3', '-I', os.path.join(HERE, 'goldens_r0580_check.py'), ROOT, d, g2], os.path.join(S, mid + '.log'))
        print('  [%s] %s (T-GOLD): %s' % ('PASS' if rc != 0 else 'FAIL', mid, 'KILLED' if rc != 0 else 'SURVIVED'))
        if rc == 0: fails += 1
else:
    print('  [SKIP] RM36, RM37: no goldens run directory given (the third argument)')
print('R0580 mutants: %d failure(s)' % fails)
sys.exit(0 if fails == 0 else 1)
PYEOF
