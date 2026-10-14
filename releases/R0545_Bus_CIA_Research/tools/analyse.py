#!/usr/bin/env python3
# r0545 scratch: symbolise PC samples. usage: analyse.py samples exe [topN]
import sys, subprocess, collections, re
sf, exe = sys.argv[1], sys.argv[2]; topn = int(sys.argv[3]) if len(sys.argv) > 3 else 40
base = None; pcs = []
for l in open(sf):
    if l.startswith('M '):
        p = l.split()
        if exe.split('/')[-1] in l and base is None and p[3] if False else False: pass
        if base is None and l.rstrip().endswith(exe.split('/')[-1]) and ' 00000000 ' in l:
            base = int(p[1].split('-')[0], 16)
    elif l.startswith('S '):
        pcs.append(int(l[2:], 16))
if base is None: sys.exit('no base')
offs = collections.Counter(pc - base for pc in pcs)
uniq = sorted(offs)
out = subprocess.run(['addr2line', '-f', '-i', '-C', '-e', exe] + [hex(o) for o in uniq], capture_output=True, text=True).stdout.split('\n')
# addr2line -i prints, per address, pairs (func, file:line) innermost first; need separators: use -a to delimit
out = subprocess.run(['addr2line', '-a', '-f', '-i', '-C', '-e', exe] + [hex(o) for o in uniq], capture_output=True, text=True).stdout.split('\n')
info = {}; cur = None
i = 0
while i < len(out):
    l = out[i]
    if l.startswith('0x') and re.fullmatch(r'0x[0-9a-f]+', l):
        cur = int(l, 16); info[cur] = []; i += 1
    elif l == '':
        i += 1
    else:
        fn = l; loc = out[i+1] if i + 1 < len(out) else ''
        info[cur].append((fn, loc)); i += 2
tot = len(pcs)
inner = collections.Counter(); outer = collections.Counter(); lines = collections.Counter(); cia = 0
for o, c in offs.items():
    ch = info.get(o) or [('??', '??')]
    inner[ch[0][0]] += c; outer[ch[-1][0]] += c; lines[ch[0][1].split('/')[-1]] += c
print('samples', tot, 'exe', exe)
print('--- by innermost function (inlined callee counted as itself)')
for k, v in inner.most_common(topn): print('%6.2f%%  %s' % (100.0 * v / tot, k))
print('--- by outermost (non-inlined) function')
for k, v in outer.most_common(topn): print('%6.2f%%  %s' % (100.0 * v / tot, k))
import json; json.dump({'tot': tot, 'inner': inner, 'outer': outer, 'lines': lines.most_common(400)}, open(sf + '.json', 'w'))
