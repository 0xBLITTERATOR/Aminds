#!/usr/bin/env python3
"""attrib_all.py <elf> <srcroot> <symbol> : instructions of <symbol> attributed, by DWARF innermost (inlined) line, to
(file, function) pairs of the machine sources under <srcroot>/src/machine; plus the symbol's size."""
import sys, re, bisect, collections, os, subprocess
TC = os.path.expanduser('~/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin/aarch64-none-elf-')
elf, root, want = sys.argv[1:4]
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from linemap import decoded
rows = decoded(elf); addrs = [r[0] for r in rows]
fstarts = {}
def starts(base):
    if base in fstarts: return fstarts[base]
    p = None
    for d, _, fs in os.walk(root + '/src'):
        if base in fs: p = os.path.join(d, base); break
    L = []
    if p:
        for i, l in enumerate(open(p, errors='replace'), 1):
            m = re.match(r'^(?:static\s+)?(?:inline\s+)?(?:const\s+)?(?:struct\s+)?[A-Za-z_0-9]+[\s\*]+([A-Za-z_][A-Za-z_0-9]*)\s*\(', l)
            if m and not l.rstrip().endswith(';'): L.append((i, m.group(1)))
    fstarts[base] = L; return L
def fn_of(base, n):
    L = starts(base); k = bisect.bisect_right([s for s, _ in L], n) - 1
    return L[k][1] if k >= 0 else '?'
dis = subprocess.run([TC + 'objdump', '-d', '--no-show-raw-insn', elf], capture_output=True, text=True).stdout
cnt = collections.Counter(); sym = None; first = last = None; n = 0
for l in dis.splitlines():
    m = re.match(r'^([0-9a-f]+) <(.+)>:$', l)
    if m: sym = m.group(2); continue
    if sym != want: continue
    m = re.match(r'^\s*([0-9a-f]+):\s', l)
    if not m: continue
    a = int(m.group(1), 16); n += 1; first = first or a; last = a
    k = bisect.bisect_right(addrs, a) - 1
    if k < 0: continue
    _, f, ln = rows[k]; cnt[(f, fn_of(f, ln))] += 1
print('symbol %s: %d instructions, %d bytes' % (want, n, (last - first + 4) if n else 0))
for (f, fn), c in sorted(cnt.items()): print('  %-18s %-34s %5d' % (f, fn, c))
