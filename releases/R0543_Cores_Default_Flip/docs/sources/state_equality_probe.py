#!/usr/bin/env python3
"""R0543 Gate 0 (G0 section 4.3) - THE STATE FIELDS OF THE STATUS LINE, COMPARED ACROSS TWO CAPTURES BY t.
    python3 -I -B state_equality_probe.py CAPTURE_A CAPTURE_B
The status line "[R0449 KS] t=Ns frame=.. pc=.. dmacon=.. bplcon0=.. color00=.. ratio=.. max_step_cck=.. dsk_overflows=.. dsk_underruns=.. dsk=..
chng=.. gen=.." is printed when the emulated clock crosses a multiple of 5 s, so its machine-state fields are a function of the emulated machine
alone. This probe prints, for the windows both captures hold (30 <= t is NOT applied: every t), how many have identical frame, pc, dmacon, bplcon0,
color00, dsk, chng and gen. It measures; it judges nothing. (A research probe; the sitting's rule is written at Gate 1 and Gate 3.)"""
import re, sys
PAT = re.compile(r'^\[R0449 KS\] t=(\d+)s frame=(\d+) pc=(\S+) dmacon=(\S+) bplcon0=(\S+) color00=(\S+) ratio=\d+ max_step_cck=\d+ '
                 r'dsk_overflows=(\d+) dsk_underruns=(\d+) dsk=(\S+) chng=(\d+) gen=(\d+)')
def rd(path):
    d = {}
    for l in open(path, errors='replace'):
        m = PAT.match(l)
        if m:
            g = m.groups()
            d[int(g[0])] = g[1:6] + g[8:]
    return d
a, b = rd(sys.argv[1]), rd(sys.argv[2])
common = sorted(set(a) & set(b))
eq = [t for t in common if a[t] == b[t]]
print("%s vs %s: windows in common %d, identical state fields %d" % (sys.argv[1].split('/')[-1], sys.argv[2].split('/')[-1], len(common), len(eq)))
for t in [t for t in common if a[t] != b[t]][:5]:
    print("  differs at t=%d: %s | %s" % (t, a[t], b[t]))
