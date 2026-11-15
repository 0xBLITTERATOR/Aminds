#!/usr/bin/env python3
"""sym.py <elf> <trace.bin> : per-function and per (file,line) dynamic instruction counts of a PC trace (host binary, addr2line, innermost inline frame)."""
import sys, struct, subprocess, collections, os, pickle
elf, tr = sys.argv[1], sys.argv[2]
data = open(tr, 'rb').read(); pcs = struct.unpack('<%dQ' % (len(data) // 8), data)
cnt = collections.Counter(pcs); uniq = sorted(cnt)
cache = tr + '.sym.pkl'
out = subprocess.run(['addr2line', '-f', '-e', elf] + ['%x' % a for a in uniq], capture_output=True, text=True).stdout.split('\n')
m = {}
for i, a in enumerate(uniq):
    fn = out[2 * i]; fl = out[2 * i + 1]
    f, _, ln = fl.rpartition(':'); ln = ln.split(' ')[0]
    m[a] = (fn, os.path.basename(f), int(ln) if ln.isdigit() else 0)
pickle.dump((cnt, m), open(cache, 'wb'))
byfn = collections.Counter()
for a, c in cnt.items(): byfn[m[a][0]] += c
tot = sum(cnt.values())
print('total %d instructions, %d distinct PCs' % (tot, len(uniq)))
for fn, c in byfn.most_common(40): print('%8d %5.1f%%  %s' % (c, 100.0 * c / tot, fn))
