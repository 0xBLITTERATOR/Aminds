#!/usr/bin/env python3
"""attrib.py <dis> <lines> <src_am_chipset.c> : instructions of the image attributed to the audio functions of am_chipset.c
(innermost inlined line), per containing symbol."""
import sys, re, bisect, collections, os
dis, lines, src = sys.argv[1:4]
rows = []
for l in open(lines):
    a, f, n = l.split(); rows.append((int(a, 16), f, int(n)))
rows.sort(); addrs = [r[0] for r in rows]
# function line ranges in the source
fstart = []
for i, l in enumerate(open(src), 1):
    m = re.match(r'^(?:static\s+)?(?:inline\s+)?(?:const\s+)?(?:struct\s+)?[A-Za-z_0-9]+[\s\*]+([A-Za-z_][A-Za-z_0-9]*)\s*\(', l)
    if m and not l.rstrip().endswith(';'): fstart.append((i, m.group(1)))
def fn_of(n):
    k = bisect.bisect_right([s for s, _ in fstart], n) - 1
    return fstart[k][1] if k >= 0 else '?'
cnt = collections.Counter(); sym = None
for l in open(dis):
    m = re.match(r'^[0-9a-f]+ <(.+)>:$', l)
    if m: sym = m.group(1); continue
    m = re.match(r'^\s*([0-9a-f]+):\s', l)
    if not m or sym is None: continue
    a = int(m.group(1), 16); k = bisect.bisect_right(addrs, a) - 1
    if k < 0: continue
    _, f, n = rows[k]
    if f == os.path.basename(src):
        fn = fn_of(n)
        if fn.startswith('aud_') or fn in ('am_chipset_aud_percnt',):
            cnt[(sym, fn)] += 1
for (s, fn), c in sorted(cnt.items()):
    print('%-36s %-22s %5d instructions' % (s, fn, c))
