#!/usr/bin/env python3
"""R0558 Gate 0 follow-up (his Q6 sì): where R0556's +4.5 % of core 0 went. Compares field-tagged PC samples (r0558_prof.c, 4 kHz) of two builds of the same
machine (A = 7cf18bdb, R0553's merge: no R0556; B = dabf1c90, R0556's merge: only am_chipset.c and am_denise.c differ in src/), several runs each.
usage: compare_samples.py exeA exeB A_run1,A_run2,.. B_run1,B_run2,..
Per run: ms = samples / 4 (4 kHz, wall clock; the runs are alone on the host). Denise = am_denise.c and bus_den_* (not core 0)."""
import sys, subprocess, collections, re
exeA, exeB = sys.argv[1], sys.argv[2]
A = sys.argv[3].split(','); B = sys.argv[4].split(',')
def load(exe, files):
    runs = []
    for f in files:
        base = None; pcs = []
        for l in open(f):
            if l[0] == 'M':
                p = l.split()
                if base is None and l.rstrip().endswith(exe.split('/')[-1]) and p[3] == '00000000': base = int(p[1].split('-')[0], 16)
            elif l[0] == 'S':
                pcs.append(int(l.split()[2], 16))
        runs.append((base, pcs))
    uniq = sorted({pc - b for b, pcs in runs for pc in pcs})
    res = {}
    for i in range(0, len(uniq), 20000):
        chunk = uniq[i:i + 20000]
        out = subprocess.run(['addr2line', '-a', '-f', '-i', '-C', '-e', exe] + [hex(o) for o in chunk], capture_output=True, text=True).stdout.split('\n')
        cur = None; j = 0
        while j < len(out):
            l = out[j]
            if re.fullmatch(r'0x[0-9a-f]+', l): cur = int(l, 16); res[cur] = []; j += 1
            elif l == '': j += 1
            else: res[cur].append((l, out[j + 1] if j + 1 < len(out) else '')); j += 2
    return runs, res
def tally(exe, files):
    runs, res = load(exe, files)
    fn = collections.Counter(); fl = collections.Counter(); outer = collections.Counter(); tot = 0; den = 0
    for base, pcs in runs:
        for pc in pcs:
            ch = res.get(pc - base) or [('??', '??')]
            files_ = [c[1].split('/')[-1].split(':')[0] for c in ch]
            isden = any(f == 'am_denise.c' for f in files_) or any(c[0].startswith(('bus_den', 'rx_')) for c in ch)
            tot += 1
            if isden: den += 1; continue
            fn[ch[0][0]] += 1; fl[ch[0][1].split('/')[-1]] += 1; outer[ch[-1][0]] += 1
    n = len(runs)
    return {k: v / n / 4.0 for k, v in fn.items()}, {k: v / n / 4.0 for k, v in fl.items()}, {k: v / n / 4.0 for k, v in outer.items()}, tot / n / 4.0, den / n / 4.0
fa, la, oa, ta, da = tally(exeA, A)
fb, lb, ob, tb, db = tally(exeB, B)
print('run totals (ms, mean of %d / %d runs): A all %.0f, Denise %.0f, core 0 side %.0f | B all %.0f, Denise %.0f, core 0 side %.0f | core 0 side delta %+.1f %%' % (len(A), len(B), ta, da, ta - da, tb, db, tb - db, 100 * ((tb - db) / (ta - da) - 1)))
for title, a, b in (('by innermost function (inlined callee counted as itself)', fa, fb), ('by outermost (non-inlined) function', oa, ob)):
    print('\n--- ' + title + ': ms per run, A, B, delta (B - A), sorted by |delta|')
    keys = set(a) | set(b)
    for k in sorted(keys, key=lambda k: -abs(b.get(k, 0) - a.get(k, 0)))[:18]:
        print('%-44s %8.1f %8.1f %+8.1f' % (k[:44], a.get(k, 0), b.get(k, 0), b.get(k, 0) - a.get(k, 0)))
for tag, d in (('A (R0553, no R0556)', la), ('B (R0556)', lb)):
    print('\n--- hottest source lines of am_chipset.c in %s (ms per run; line numbers are the build\'s own)' % tag)
    for k, v in sorted(((k, v) for k, v in d.items() if k.startswith('am_chipset.c')), key=lambda kv: -kv[1])[:14]:
        print('%-30s %8.1f' % (k[:30], v))
