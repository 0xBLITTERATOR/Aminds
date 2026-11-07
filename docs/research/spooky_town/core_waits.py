# Research (Roadmap §6), 2026-11-07: per-window core-0 waits on core 1 (fq, merge, wrap) from an H capture's cores: block.
# Usage: python3 -I core_waits.py <capture>. Ticks are CNTPCT at 54 MHz (board_cores.c bc_cntpct); wall = 5 s x 100 / ratio.
import re, sys
KV = re.compile(r'(\w+)=(\$?[0-9A-Fa-f.-]+)')
prev = None
print(" t   bplcon0 ratio  wall_s  wait_s  wait%   fq_n   mw_n  ww_spun  ipc  late")
for line in open(sys.argv[1], 'rb'):
    line = line.decode('latin-1')
    if '[R0449 KS] t=' not in line or 'cores: kind' not in line: continue
    head, cores = line.split('cores:')
    d = dict(KV.findall(head)); c = dict(KV.findall(cores))
    t = int(d['t'].rstrip('s')) if 't' in d else None
    t = int(re.search(r't=(\d+)s', head).group(1))
    cur = {k:int(c[k]) for k in ('fqw','ww','wws','mw','fqt','wwt','mwt')}
    ratio = int(d['ratio'])
    if prev:
        dt = {k:cur[k]-prev[k] for k in cur}
        wall = 5.0*100/ratio if ratio else float('nan')
        wait = (dt['fqt']+dt['wwt']+dt['mwt'])/54e6
        print(f"{t:3d} {d['bplcon0']}  {ratio:4d}  {wall:6.2f}  {wait:6.3f}  {100*wait/wall:5.1f}  {dt['fqw']:5d} {dt['mw']:6d} {dt['wws']:7d}  {d['ipc_x100']:>4} {d['late']:>4}")
    prev = cur
