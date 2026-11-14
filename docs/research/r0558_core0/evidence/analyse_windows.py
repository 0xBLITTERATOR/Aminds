#!/usr/bin/env python3
"""R0558 Gate 0: symbolise a field-tagged PC sample file (r0558_prof.c) and print, per 5 s window (250 fields), the shares by component.
usage: analyse_windows.py samples exe out_prefix
Component = by the innermost inlined function's SOURCE FILE and function name prefix (the categories of R0545's cats.py, extended).
Denise = am_denise.c + bus_den_*; Paula output = am_paula.c; the rest is 'the bus process' (core 0's side).
"""
import sys, subprocess, collections, re, json
sf, exe, outp = sys.argv[1], sys.argv[2], sys.argv[3]
base=None; samples=[]
for l in open(sf):
    if l[0]=='M':
        p=l.split()
        if base is None and l.rstrip().endswith(exe.split('/')[-1]) and p[3]=='00000000': base=int(p[1].split('-')[0],16)
    elif l[0]=='S':
        _,f,pc=l.split(); samples.append((int(f),int(pc,16)))
if base is None: sys.exit('no base')
uniq=sorted({pc-base for f,pc in samples})
res={}
for i in range(0,len(uniq),20000):
    chunk=uniq[i:i+20000]
    out=subprocess.run(['addr2line','-a','-f','-i','-C','-e',exe]+[hex(o) for o in chunk],capture_output=True,text=True).stdout.split('\n')
    cur=None;j=0
    while j<len(out):
        l=out[j]
        if re.fullmatch(r'0x[0-9a-f]+',l): cur=int(l,16); res[cur]=[]; j+=1
        elif l=='': j+=1
        else:
            res[cur].append((l,out[j+1] if j+1<len(out) else '')); j+=2
def comp(ch):
    # ch: list of (func, file:line) innermost first
    files=[c[1].split('/')[-1].split(':')[0] for c in ch]; fns=[c[0] for c in ch]
    f0,n0=files[0],fns[0]
    if any(f=='am_denise.c' for f in files) or any(n.startswith('bus_den') or n.startswith('rx_den') for n in fns): return 'denise'
    if 'am_paula.c' in files: return 'paula'
    if f0=='am_cpu.c' or f0.startswith('am_cpu') or 'am_m68k' in f0: return 'cpu68k'
    if n0.startswith('blt_') or 'blt_' in n0: return 'blitter'
    if n0.startswith('cop_'): return 'copper'
    if n0.startswith('aud_'): return 'audio'
    if n0.startswith('bpl_'): return 'bitplane'
    if n0.startswith('spr_'): return 'sprite'
    if n0.startswith('dsk_') or 'drive' in f0: return 'disk'
    if f0=='am_cia.c' : return 'cia'
    if n0.startswith('ser_'): return 'serial'
    if f0=='am_memory.c': return 'memory'
    if f0=='am_bus.c': return 'bus'
    if f0=='am_timing.c': return 'timing'
    if f0=='am_chipset.c': return 'chipset_other'
    if f0=='am_machine.c': return 'machine'
    return 'other:'+f0
W=250
by=collections.defaultdict(collections.Counter); funcs=collections.defaultdict(collections.Counter)
for f,pc in samples:
    ch=res.get(pc-base) or [('??','??')]
    c=comp(ch); w=f//W
    by[w][c]+=1; funcs[w][ch[0][0]]+=1
cats=sorted({c for w in by for c in by[w]},key=lambda c:-sum(by[w][c] for w in by))
json.dump({'by':{w:dict(v) for w,v in by.items()},'funcs':{w:dict(v.most_common(25)) for w,v in funcs.items()}},open(outp+'.json','w'))
print('window(t_end s) samples bus_share(non-denise,non-paula) | % of whole run per component')
hdr=' t   n    '+' '.join('%8s'%c[:8] for c in cats[:14]); print(hdr)
for w in sorted(by):
    n=sum(by[w].values()); print('%3d %5d '%((w+1)*5,n)+' '.join('%8.1f'%(100.0*by[w][c]/n) for c in cats[:14]))
