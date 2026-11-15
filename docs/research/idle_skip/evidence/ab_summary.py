#!/usr/bin/env python3 -I
import sys, collections, statistics as st
d = collections.defaultdict(list); ld = collections.defaultdict(list)
for ln in open(sys.argv[1]).read().split('\n')[1:]:
    p = ln.split()
    if len(p) < 6: continue
    d[(p[0], p[2])].append(float(p[4])); ld[(p[0], p[2])].append(float(p[5]))
for t in ('capri', 'sota', 'wb', 'spooky'):
    b = d.get((t, '0:2:0'))
    if not b: continue
    mb = min(b)
    for cfg in ('0:2:0', '1:2:0', '1:2:1', '3:2:0'):
        v = d.get((t, cfg))
        if not v: continue
        print(f"{t:7s} {cfg:6s} n={len(v)} min {min(v):.3f} median {st.median(v):.3f} max {max(v):.3f} ms/field  spread {(max(v)-min(v))/min(v)*100:.1f}%  vs base min {(min(v)/mb-1)*100:+.1f}% median {(st.median(v)/st.median(b)-1)*100:+.1f}%  load {min(ld[(t,cfg)]):.1f}-{max(ld[(t,cfg)]):.1f}")
