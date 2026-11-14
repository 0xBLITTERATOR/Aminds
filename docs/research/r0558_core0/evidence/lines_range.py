#!/usr/bin/env python3
"""R0558: per-source-line ms (mean of runs) of am_chipset.c lines LO..HI for two builds (samples as in compare_samples.py). usage: lines_range.py exeA srcA samplesA exeB srcB samplesB LO_A HI_A LO_B HI_B"""
import sys, subprocess, collections, re
def tally(exe, files):
    runs = []
    for f in files.split(','):
        base = None; pcs = []
        for l in open(f):
            if l[0] == 'M':
                p = l.split()
                if base is None and l.rstrip().endswith(exe.split('/')[-1]) and p[3] == '00000000': base = int(p[1].split('-')[0], 16)
            elif l[0] == 'S': pcs.append(int(l.split()[2], 16))
        runs.append((base, pcs))
    uniq = sorted({pc - b for b, pcs in runs for pc in pcs}); res = {}
    for i in range(0, len(uniq), 20000):
        chunk = uniq[i:i + 20000]
        out = subprocess.run(['addr2line', '-a', '-f', '-i', '-C', '-e', exe] + [hex(o) for o in chunk], capture_output=True, text=True).stdout.split('\n')
        cur = None; j = 0
        while j < len(out):
            l = out[j]
            if re.fullmatch(r'0x[0-9a-f]+', l): cur = int(l, 16); res[cur] = []; j += 1
            elif l == '': j += 1
            else: res[cur].append((l, out[j + 1] if j + 1 < len(out) else '')); j += 2
    c = collections.Counter()
    for base, pcs in runs:
        for pc in pcs:
            ch = res.get(pc - base) or []
            for fn, loc in ch[:1]:
                m = re.match(r'.*/(am_chipset\.c):(\d+)', loc)
                if m: c[int(m.group(2))] += 1
    return {k: v / len(runs) / 4.0 for k, v in c.items()}
ea, sa, fa, eb, sb, fb, la, ha, lb, hb = sys.argv[1:11]
A = tally(ea, fa); B = tally(eb, fb)
srcA = open(sa).read().split('\n'); srcB = open(sb).read().split('\n')
tot = lambda d, lo, hi: sum(v for k, v in d.items() if lo <= k <= hi)
print('sum over the range: A %.0f ms, B %.0f ms' % (tot(A, int(la), int(ha)), tot(B, int(lb), int(hb))))
for tag, d, src, lo, hi in (('A', A, srcA, int(la), int(ha)), ('B', B, srcB, int(lb), int(hb))):
    print('\n--- %s: lines %d-%d with >= 30 ms (mean of runs)' % (tag, lo, hi))
    for k in sorted(d):
        if lo <= k <= hi and d[k] >= 30: print('%5d %7.1f  %s' % (k, d[k], src[k - 1].strip()[:110]))
