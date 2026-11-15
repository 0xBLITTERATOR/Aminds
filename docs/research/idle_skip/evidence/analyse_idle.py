#!/usr/bin/env python3 -I
"""Reads an .idle file written by idle_instr.c (bench_idle, IDLE_ON=1) and prints, for a window range (1 window = 50 fields = 1 s of Amiga time):
 total clocks, idle fraction per variant, the share of all clocks that lie in idle runs of length >= L (a run's first clock is not counted: it is the clock at which
 the horizon would be learned, so the skippable part of a run of length n is n-1), and the mean run length.
variants: k = 3*a + level.  a=0 strict diff (any change of the chipset state);
          a=1 an audio period-counter step in an output state is closed-form (what R0559's lazy audio makes it); a=2 also a CIA timer-counter step (R0561's lazy CIA); a=3 also a serial bit-counter step.
          level 0 = A (cut at every 68000 bus cycle / settle segment, tap clocks are events), 1 = B (cut only at a 68000 register-space access, taps events), 2 = Bt (taps closed-form).
usage: analyse_idle.py file w0 w1 [verbose]"""
import sys
NB = 40
def bins():
    lo = [None] + [(i, i) for i in range(1, 33)] + [(33, 48), (49, 64), (65, 96), (97, 128), (129, 192), (193, 227), (228, 10**9)]
    return lo
def load(fn):
    W = {}
    for ln in open(fn):
        p = ln.split()
        if p[0] == 'W': W.setdefault(int(p[1]), {})['total'] = int(p[3]); W[int(p[1])]['orig_tot'] = list(map(int, p[5:8]))
        elif p[0] == 'O': W[int(p[1])]['oi'] = [int(p[4]), int(p[6]), int(p[8]), int(p[11]), int(p[13]), int(p[15])]
        elif p[0] == 'V':
            i, k = int(p[1]), int(p[2]); idle = int(p[4]); j = p.index('sum')
            cnt = list(map(int, p[6:j])); sm = list(map(int, p[j + 1:]))
            W[i].setdefault('v', {})[k] = (idle, [0] + cnt, [0] + sm)
        elif p[0] == 'G': W[int(p[1])]['g'] = [int(p[3]), int(p[5]), int(p[7]), int(p[9])] + list(map(int, p[11:]))
        elif p[0] == 'H': W[int(p[1])].setdefault('h', {})[int(p[2])] = list(map(int, p[3:]))
    return W
def agg(W, w0, w1):
    tot = 0; V = {}; ot = [0, 0, 0]; oi = [0] * 6; H = {}; G = [0] * 15
    for i in range(w0, w1):
        if i not in W or 'v' not in W[i]: continue
        w = W[i]; tot += w['total']
        for k in range(3): ot[k] += w['orig_tot'][k]
        for k in range(6): oi[k] += w['oi'][k]
        for k in range(15): G[k] += w['g'][k]
        for k, (idle, cnt, sm) in w['v'].items():
            a = V.setdefault(k, [0, [0] * NB, [0] * NB]); a[0] += idle
            for b in range(NB): a[1][b] += cnt[b]; a[2][b] += sm[b]
        for k, h in w.get('h', {}).items():
            a = H.setdefault(k, [0] * 227)
            for x in range(227): a[x] += h[x]
    return tot, V, ot, oi, H, G
def skippable(cnt, sm, L):
    """sum over runs with n >= L of (n-1); bins: exact up to 32, then ranges (use the bin's mean for the partial-range ones: runs in a range bin are counted whole when the bin's lower edge >= L)"""
    r = 0
    lo = bins()
    for b in range(1, NB):
        if cnt[b] == 0: continue
        if lo[b][0] >= L: r += sm[b] - cnt[b]
    return r
if __name__ == '__main__':
    fn, w0, w1 = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]); verbose = len(sys.argv) > 4
    W = load(fn); tot, V, ot, oi, H, G = agg(W, w0, w1)
    names = ['V0-A', 'V0-B', 'V0-Bt', 'V1-A', 'V1-B', 'V1-Bt', 'V2-A', 'V2-B', 'V2-Bt', 'V3-A', 'V3-B', 'V3-Bt']
    print(f"{fn} windows {w0}-{w1 - 1}: total clocks {tot}  (by origin: elapse {ot[0]/tot*100:.1f}%  grant-wait {ot[1]/tot*100:.2f}%  settle {ot[2]/tot*100:.1f}%)")
    print("  variant   idle%   runs   meanlen | skippable share of all clocks, runs >= L:  2     3     4     6     8    16    32   (then bound-counting runs = n-1)")
    for k in range(12):
        idle, cnt, sm = V[k]; nr = sum(cnt)
        row = [skippable(cnt, sm, L) / tot * 100 for L in (2, 3, 4, 6, 8, 16, 32)]
        print(f"  {names[k]:6s} {idle/tot*100:6.2f} {nr:10d} {idle/max(nr,1):7.2f} | " + " ".join(f"{x:5.1f}%" for x in row))
    print(f"  V3-B idle clocks by origin: elapse {oi[0]} grant {oi[1]} settle {oi[2]} ; V3-A: elapse {oi[3]} grant {oi[4]} settle {oi[5]}")
    gn = ['bpl', 'cop', 'spr', 'aud', 'dsk', 'ser', 'pot', 'cia', 'blt', 'clx', 'regs']
    print(f"  event clocks (V3 definition) {G[0]/tot*100:.2f}% of clocks: line-end {G[2]/tot*100:.2f}%, tap {G[3]/tot*100:.2f}%; clocks in which a field group changed: " + ' '.join(f'{gn[i]} {G[4+i]/tot*100:.2f}%' for i in range(11)))
    if verbose:
        for k in (9, 10):
            idle, cnt, sm = V[k]; print(f"  hist {names[k]} (run length: runs / clocks)")
            lo = bins()
            for b in range(1, NB):
                if cnt[b]: print(f"    {lo[b][0]:4d}-{lo[b][1] if lo[b][1] < 10**8 else 'inf':>4}: {cnt[b]:9d} {sm[b]:11d}")
        h = H[10]; n = tot / 227.0
        print("  V3-B idle fraction by hpos (per 8 clocks): " + " ".join(f"{sum(h[x:x+8])/(8*n)*100:.0f}" for x in range(0, 227, 8)))
