#!/usr/bin/env python3
"""Per image: the real addresses (nm + offsetof from the host compiler, same AAPCS64 layout), the path memcpy.isra.0 takes for each of
Denise's three row copies and the log's copy, and the instructions executed (the SHIPPED code, interpreted by a64.py).
usage: analyse.py <tag> [first_period] [periods]"""
import sys, re, itertools
sys.path.insert(0, '/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad')
import a64
S = '/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/'
tag = sys.argv[1]
first = int(sys.argv[2]) if len(sys.argv) > 2 else 258
pers = int(sys.argv[3]) if len(sys.argv) > 3 else 640
lay = dict(l.strip().split('=') for l in open(S + 'lay-%s.txt' % tag))
lay = {k: int(v) for k, v in lay.items()}
nm = {}
for l in open(S + '%s.nm' % tag):
    p = l.split()
    if len(p) == 4:
        nm[p[3]] = int(p[0], 16)
gm = nm['g_machine.lto_priv.0']; gl = nm['g_pres_log']
ins = a64.load(S + '%s.dis' % tag, 'memcpy.isra.0')
start = min(ins)

def cov(c, d, s, n):
    """every destination byte written exactly once, every source byte read exactly once (word accesses expanded)"""
    w = {}; r = {}
    mis = 0
    for kind, a, sz in c.mem:
        if kind.startswith('str') or kind == 'stp':
            for b in range(a, a + sz): w[b] = w.get(b, 0) + 1
        else:
            for b in range(a, a + sz): r[b] = r.get(b, 0) + 1
        nat = sz if kind not in ('ldp', 'stp') else sz // 2
        if a % nat: mis += 1
    ok = all(w.get(b, 0) == 1 for b in range(d, d + n)) and len(w) == n and all(r.get(b, 0) >= 1 for b in range(s, s + n)) and len(r) == n
    return ok, mis

def one(d, s, n):
    c = a64.run(ins, start, [d, s, n])
    ok, mis = cov(c, d, s, n)
    return c.count, ok, mis

dl = gm + lay['den_off']
res = {}
print('image %s: g_machine=%#x (mod16 %d) g_pres_log=%#x (mod16 %d); log copy periods [%d,%d) = %d bytes' % (tag, gm, gm % 16, gl, gl % 16, first, first + pers, pers * 2))
tot = {}
for name, srcoff, rowoff, n in (('den_line->colour', 'den_line', 'row_colour', 1824), ('den_code->code', 'den_code', 'row_code', 912), ('den_spr->spr', 'den_spr', 'row_spr', 912)):
    cnts = []
    for k, cur in itertools.product((0, 1), (0, 1)):
        d = dl + lay['ring'] + k * lay['ring_stride'] + lay[rowoff]
        s = dl + lay[srcoff] + cur * (n)
        cnt, ok, mis = one(d, s, n)
        cnts.append(cnt)
        print('  %-18s ring%d cur%d  dest mod16=%2d src mod16=%2d (d-s mod 8=%d, mod 4=%d)  n=%d  instr=%6d (%.3f/B)  coverage %s  misaligned-natural=%d' % (name, k, cur, d % 16, s % 16, (d - s) % 8, (d - s) % 4, n, cnt, cnt / n, 'ok' if ok else 'FAIL', mis))
    tot[name] = sum(cnts) / len(cnts)
cnts = []
for k, j in itertools.product((0, 1), (0, 1)):
    d = gl + k * lay['pres_stride'] + lay['pres_colour'] + 2 * first
    s = dl + lay['ring'] + j * lay['ring_stride'] + lay['row_colour'] + 2 * first
    n = pers * 2
    cnt, ok, mis = one(d, s, n)
    cnts.append(cnt)
    print('  %-18s slot%d ring%d  dest mod16=%2d src mod16=%2d (d-s mod 8=%d, mod 4=%d)  n=%d  instr=%6d (%.3f/B)  coverage %s  misaligned-natural=%d' % ('log colour window', k, j, d % 16, s % 16, (d - s) % 8, (d - s) % 4, n, cnt, cnt / n, 'ok' if ok else 'FAIL', mis))
tot['log'] = sum(cnts) / len(cnts)
den = tot['den_line->colour'] + tot['den_code->code'] + tot['den_spr->spr']
print('  MEAN per line (4 parity combos each): Denise 3 copies %.0f + log %.0f = %.0f instructions (memcpy bodies only; call, argument set-up and ret not included: +~10 per call)' % (den, tot['log'], den + tot['log']))
