#!/usr/bin/env python3
# R0580 (specs/right_edge.txt RE-11.2-RE-11.5, T-GOLD) - the checks of goldens_r0580.sh. Usage: goldens_r0580_check.py ROOT RUNS G2OUT
# (RUNS: goldens_r0580.sh's runs/<variant>.<title>/{manifest,fh,rows,err.txt,rc}; G2OUT: Gate 2's run_b1 outputs, whose mode-0 band hashes are
# the base Reference's - run_g3_titles.sh.txt checks the base exporter equal to them byte for byte). Run with python3 -I.
#  (1) golden/capricorn_one and golden/workbench_13: the clean export equals the committed manifest in every line but "machine" (RE-11.3: identical).
#  (2) golden/state_of_the_art: the clean export against the committed manifest differs in 8,828 F lines (the ratified cell, RE-11.3): the frame
#      hash in 8,822 and same_as_previous ALONE in 6 (RE-11.2's measured figures), audio, samples and lines identical in every differing line, and
#      same_as_previous in the clean export a function of its frame hashes (1 iff equal to the previous field's); the S lines name the same stages
#      at the same fields (no field shifts), their hashes may move; the END line's field count equal. The first differing field is printed (243).
#      [Gate 3, 2026-12-05, TA-16: the first run's check wanted the frame hash to differ in EVERY differing line, against RE-11.2's own "same_as_previous
#       alone in 6"; corrected to the specification's figures, the six fields printed.]
#  (3) THE EXPLANATION DUTY (RE-11.4, REVISION 3): B15's band hashes against the base's (Gate 2 mode 0): on State of the Art only the tail bands T and
#      t (row periods 0..29) may differ, never M, H, h or the row sequence S; on Capricorn One, Workbench 1.3 and Spooky Town no band differs.
#  (4) The probe changes nothing: the clean export's F lines equal B15's (the probed variant of the same tree) on the three golden titles.
#  (5) R-noS (RE-11.5): equal to B15 on all four titles, F lines and every row hash.
#  (6) R-noV (RE-11.5): differs from B15 on State of the Art ONLY on rows where RE-3's carry acts: every differing row's line (its global line number,
#      the fields' row counts summed, AMROWS1) is one the nVT variant logged with den_vprev != the line's own vertical state at hpos 0. The literal
#      row set is printed beside it: RE-11.5's "only in rows 0 and 308" (Gate 0's V0 figure, without the gate) is G3-F6, returned to him.
#      [Gate 3, 2026-12-05, G3-F6: the first run read rows 0, 308, 313 and 40 others; every one is a carry row (the second run proves it).]
#  (7) R-B30 (RE-11.5, MEASURED, not predicted): its F lines, rows and bands against B15's, and the first differing field F_B30, PRINTED (no pass
#      or fail of its own: Gate 3 explains every difference or returns it).
import sys, os, struct
root, runs, g2 = sys.argv[1], sys.argv[2], sys.argv[3]
fails = 0
def ok(c, msg):
    global fails
    print('  [%s] %s' % ('PASS' if c else 'FAIL', msg))
    if not c: fails += 1
def man(p):
    F, S, other = {}, [], []
    for l in open(p):
        l = l.rstrip('\n')
        if l.startswith('F '): x = l.split(); F[int(x[1])] = x[2:]
        elif l.startswith('S '): S.append(l.split())
        else: other.append(l)
    return F, S, other
def fh(p): return [l.split()[1:] for l in open(p) if len(l.split()) == 7]
def rows(p):
    b = open(p, 'rb').read(); assert b[:8] == b'AMROWS1\0'; i = 8; r = {}
    while i < len(b):
        f, n = struct.unpack_from('<IH', b, i); i += 6
        r[f] = struct.unpack_from('<%dQ' % n, b, i); i += 8 * n
    return r
def run(v, t): return os.path.join(runs, '%s.%s' % (v, t))
for d in sorted(os.listdir(runs)):
    rc = open(os.path.join(runs, d, 'rc')).read().strip()
    ok(rc == '0', '%s: the export exited %s' % (d, rc))
print('(1) golden/capricorn_one and golden/workbench_13 reproduced')
for t in ('capricorn_one', 'workbench_13'):
    a = [l for l in open(os.path.join(root, 'golden', t, 'manifest.txt')) if not l.startswith('machine ')]
    b = [l for l in open(os.path.join(run('clean', t), 'manifest')) if not l.startswith('machine ')]
    ok(a == b, '%s: the clean export equals golden/%s/manifest.txt in every line but "machine" (%d lines)' % (t, t, len(a)))
print('(2) golden/state_of_the_art: the ratified change')
GF, GS, GO = man(os.path.join(root, 'golden', 'state_of_the_art', 'manifest.txt'))
NF, NS, NO = man(os.path.join(run('clean', 'state_of_the_art'), 'manifest'))
d = sorted(k for k in set(GF) | set(NF) if GF.get(k) != NF.get(k))
same_rest = all(GF.get(k) and NF.get(k) and GF[k][1:4] == NF[k][1:4] for k in d)
fr = [k for k in d if GF[k][0] != NF[k][0]]; sa = [k for k in d if GF[k][0] == NF[k][0]]
derived = all(NF[k][4] == ('1' if k > 0 and NF[k][0] == NF[k - 1][0] else '0') for k in NF)
ok(len(d) == 8828, 'F lines differing: %d (the ratified cell: 8,828); first %s' % (len(d), d[0] if d else '-'))
ok(same_rest and len(fr) == 8822 and len(sa) == 6 and all(GF[k][4] != NF[k][4] for k in sa) and derived,
   'the frame hash differs in %d (RE-11.2: 8,822), same_as_previous alone in %d (RE-11.2: 6; fields %s); audio, samples and lines identical in every '
   'differing line; same_as_previous a function of the frame hashes: %s' % (len(fr), len(sa), ','.join(map(str, sa)), derived))
ok(len(GF) == len(NF) == 12800, 'both have 12,800 F lines')
ok([s[:3] for s in GS] == [s[:3] for s in NS], 'the S lines name the same %d stages at the same fields (%d of their hashes moved)' % (len(GS), sum(1 for a, b in zip(GS, NS) if a != b)))
ge = [l for l in GO if l.startswith('END ')]; ne = [l for l in NO if l.startswith('END ')]
ok(len(ge) == len(ne) == 1 and ge[0].split()[:3] == ne[0].split()[:3], 'the END line: the same field count (%s / %s)' % (ge[0] if ge else '-', ne[0] if ne else '-'))
print('(3) the explanation duty: B15 against the base, band by band')
NAMES = ['T', 't', 'M', 'H', 'h', 'S']
for t in ('state_of_the_art', 'capricorn_one', 'workbench_13', 'spooky'):
    A = fh(os.path.join(g2, t + '.m0.fh')); B = fh(os.path.join(run('B15', t), 'fh'))
    cnt = {x: 0 for x in NAMES}
    for i in range(min(len(A), len(B))):
        for j, x in enumerate(NAMES):
            if A[i][j] != B[i][j]: cnt[x] += 1
    allowed = ('T', 't') if t == 'state_of_the_art' else ()
    bad = [x for x in NAMES if cnt[x] and x not in allowed]
    ok(len(A) == len(B) and not bad, '%s: fields %d/%d; fields whose band differs: %s%s' % (t, len(A), len(B), ' '.join('%s=%d' % (x, cnt[x]) for x in NAMES),
       '' if not bad else ' - UNEXPLAINED in %s' % ','.join(bad)))
print('(4) the probe changes nothing')
for t in ('state_of_the_art', 'capricorn_one', 'workbench_13'):
    ok(man(os.path.join(run('clean', t), 'manifest'))[0] == man(os.path.join(run('B15', t), 'manifest'))[0], '%s: the clean F lines equal the probed B15 F lines' % t)
print('(5) R-noS equals the corrected Reference (RE-4 adds no change on these titles)')
for t in ('state_of_the_art', 'capricorn_one', 'workbench_13', 'spooky'):
    a, b = run('B15', t), run('noS', t)
    ok(man(os.path.join(a, 'manifest'))[0] == man(os.path.join(b, 'manifest'))[0] and rows(os.path.join(a, 'rows')) == rows(os.path.join(b, 'rows')),
       '%s: R-noS F lines and every row hash equal B15\'s' % t)
print('(6) R-noV differs from B15 only where RE-3\'s carry acts (G3-F6: the literal "rows 0 and 308" printed beside it)')
RA, RB = rows(os.path.join(run('B15', 'state_of_the_art'), 'rows')), rows(os.path.join(run('noV', 'state_of_the_art'), 'rows'))
idx = {}; fields = 0
for f in sorted(set(RA) | set(RB)):
    a, b = RA.get(f, ()), RB.get(f, ())
    dd = [i for i in range(max(len(a), len(b))) if (a[i] if i < len(a) else None) != (b[i] if i < len(b) else None)]
    if dd: fields += 1
    for i in dd: idx[i] = idx.get(i, 0) + 1
nvF = man(os.path.join(run('noV', 'state_of_the_art'), 'manifest'))[0]
nvd = sum(1 for k in GF if GF[k] != nvF.get(k))
lines_of = {k: int(v[3]) for k, v in man(os.path.join(run('B15', 'state_of_the_art'), 'manifest'))[0].items()}
base_of, acc = {}, 0
for k in sorted(lines_of): base_of[k] = acc; acc += lines_of[k]
VT = set(int(l.split()[0]) for l in open(os.path.join(run('nVT', 'state_of_the_art'), 'vt')))
gl = []
for f in sorted(set(RA) | set(RB)):
    a, b = RA.get(f, ()), RB.get(f, ())
    # [TA-17, 2026-12-05: this read "base_of[f] + i + 1", vt3's offset (its counter starts one lower than nVT's); nVT's line n is row n - base_of[f]]
    gl += [base_of[f] + i for i in range(max(len(a), len(b))) if (a[i] if i < len(a) else None) != (b[i] if i < len(b) else None)]
cov = sum(1 for g in gl if g in VT)
neutral = man(os.path.join(run('nVT', 'state_of_the_art'), 'manifest'))[0] == man(os.path.join(run('B15', 'state_of_the_art'), 'manifest'))[0]
ok(neutral, 'the nVT line log changes nothing: its F lines equal B15\'s')
ok(gl and cov == len(gl), 'R-noV against B15: %d differing rows in %d fields, %d of them on a line where the carry acts (nVT logged %d such lines); R-noV against the old golden: %d F lines (Gate 0\'s V0: 8,816, without the gate)'
   % (len(gl), fields, cov, len(VT), nvd))
print('  [INFO] G3-F6, for his answer: RE-11.5 wrote "only in rows 0 and 308"; the rows measured (row:fields): %s' % ' '.join('%d:%d' % (i, idx[i]) for i in sorted(idx)))
print('(7) R-B30 against B15 (measured; printed)')
R30 = rows(os.path.join(run('B30', 'state_of_the_art'), 'rows'))
idx = {}; fl = []
for f in sorted(set(RA) | set(R30)):
    a, b = RA.get(f, ()), R30.get(f, ())
    dd = [i for i in range(max(len(a), len(b))) if (a[i] if i < len(a) else None) != (b[i] if i < len(b) else None)]
    if dd: fl.append(f)
    for i in dd: idx[i] = idx.get(i, 0) + 1
F15 = man(os.path.join(run('B15', 'state_of_the_art'), 'manifest'))[0]; F30 = man(os.path.join(run('B30', 'state_of_the_art'), 'manifest'))[0]
d30 = sorted(k for k in F15 if F15[k] != F30.get(k))
A = fh(os.path.join(run('B15', 'state_of_the_art'), 'fh')); B = fh(os.path.join(run('B30', 'state_of_the_art'), 'fh'))
cnt = {x: 0 for x in NAMES}
for i in range(min(len(A), len(B))):
    for j, x in enumerate(NAMES):
        if A[i][j] != B[i][j]: cnt[x] += 1
ri = sorted(idx)
print('  [INFO] R-B30: F lines differing %d (first, F_B30: %s); fields with a differing row %d; rows (row:fields) %s; bands %s'
      % (len(d30), d30[0] if d30 else 'none', len(fl), ' '.join('%d:%d' % (i, idx[i]) for i in ri[:40]) + (' ...' if len(ri) > 40 else ''),
         ' '.join('%s=%d' % (x, cnt[x]) for x in NAMES)))
print('R0580 T-GOLD checks: %d failed' % fails)
sys.exit(0 if fails == 0 else 1)
