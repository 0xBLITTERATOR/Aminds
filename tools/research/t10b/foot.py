#!/usr/bin/env python3
"""foot.py <host_elf> <trace.bin>[,<trace2.bin>...] <board.dis> <board.lines> : the board image's instructions whose innermost
source (file, line) the host trace executed, restricted to board symbols core 0 runs (core-1/core-2 workers excluded) and, for the
68000 instruction handlers, to the handlers the host trace executed. Prints the hot footprint in 64-byte lines and the L1I set
occupancy for the Cortex-A72 (48 KB, 3-way, 64-byte lines: 256 sets, set = (addr >> 6) & 255)."""
import sys, struct, subprocess, collections, os, re, bisect, pickle
host_elf, traces, dis, lines = sys.argv[1:5]
MINC = int(sys.argv[5]) if len(sys.argv) > 5 else 1
CORE_OTHER = re.compile(r'^(am_denise_replay|am_denise_process_reset_only|am_cores_worker|smp_den_worker|smp_flip|fc_|flip_|am_fb_rpi4_fc_)')
def strip(s): return re.sub(r'\.(lto_priv|constprop|isra|part|cold)(\.\d+)?', '', s)
hot_lines = set(); hot_fns = set()
for tr in traces.split(','):
    cnt, m = pickle.load(open(tr + '.sym.pkl', 'rb'))
    lc = collections.Counter()
    for a, c in cnt.items():
        fn, f, ln = m[a]; lc[(f, ln, fn)] = max(lc[(f, ln, fn)], c)
    for (f, ln, fn), c in lc.items():
        if c >= MINC: hot_lines.add((f, ln)); hot_fns.add(fn)
rows = []
for l in open(lines):
    a, f, n = l.split(); rows.append((int(a, 16), f, int(n)))
rows.sort(); addrs = [r[0] for r in rows]
sym = None; hot = []; per_sym = collections.Counter()
for l in open(dis):
    mm = re.match(r'^([0-9a-f]+) <(.+)>:$', l)
    if mm: sym = mm.group(2); continue
    mm = re.match(r'^\s*([0-9a-f]+):\s', l)
    if not mm or sym is None: continue
    a = int(mm.group(1), 16)
    if CORE_OTHER.match(sym): continue
    if sym.startswith('handle_') and strip(sym) not in hot_fns: continue
    k = bisect.bisect_right(addrs, a) - 1
    if k < 0: continue
    _, f, n = rows[k]
    if (f, n) in hot_lines:
        hot.append(a); per_sym[sym] += 1
cl = sorted(set(a >> 6 for a in hot))
sets = collections.Counter(c & 255 for c in cl)
print('hot instructions %d, hot 64-byte lines %d (%.1f KB)' % (len(hot), len(cl), len(cl) * 64 / 1024.0))
occ = collections.Counter(sets.values())
print('set occupancy (hot lines per set: number of sets): ' + ', '.join('%d:%d' % (k, occ[k]) for k in sorted(occ)))
print('sets with more than 3 hot lines: %d (lines in them %d)' % (sum(1 for v in sets.values() if v > 3), sum(v for v in sets.values() if v > 3)))
for s, c in per_sym.most_common(25): print('   %6d  %s' % (c, s))
pickle.dump((cl, per_sym), open(os.path.basename(dis) + '.hot.pkl', 'wb'))
