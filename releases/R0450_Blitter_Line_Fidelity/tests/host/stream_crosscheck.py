#!/usr/bin/env python3
"""R0450 Gate 3 - cross-check of the regenerated write stream against the
R0449 investigation's committed per-BLTSIZE snapshots.

Replays kickstart13_blitter_write_stream.txt into a shadow register file and,
at every program's BLTSIZE, compares BLTCON0/1, the C and D pointers (18-bit,
bit 0 dropped as the pointer registers do), the four modulos, both masks,
BLTADAT, BLTBDAT and BLTAPTL's low word (bit 0 dropped) with the snapshot the
investigation logged at the same BLTSIZE
(releases/R0449_Kickstart_Cold_Start/tests/host/gate0_hand/
baseline_blit_programs_and_pixel_diffs.log). A stream that dropped or invented
a write would disagree somewhere. Usage:
    python3 stream_crosscheck.py kickstart13_blitter_write_stream.txt <blits.log>
"""
import re,sys
stream,log=sys.argv[1],sys.argv[2]
sh={}; progs=[]; cur=None
for ln in open(stream):
    t=ln.split()
    if not t or t[0].startswith('#'): continue
    if t[0]=='prog': cur=(int(t[1]),t[2]); continue
    if t[0]=='w': sh[int(t[2],16)]=int(t[4],16); continue
    if t[0]=='end': progs.append((cur,dict(sh)))
snap={}
for ln in open(log):
    m=re.match(r'prog #(\d+) .*con0=(\w+) con1=(\w+) A=(\w+) B=(\w+) C=(\w+) D=(\w+) amod=(\w+) bmod=(\w+) cmod=(\w+) dmod=(\w+) afwm=(\w+) alwm=(\w+) adat=(\w+) bdat=(\w+)',ln)
    if m: g=[int(x,16) for x in m.groups()]; snap[int(m.group(1))]=g[1:]
bad=0
for (n,kind),s in progs:
    if n not in snap: print("no snapshot for",n); bad+=1; continue
    con0,con1,A,B,C,D,amod,bmod,cmod,dmod,afwm,alwm,adat,bdat=snap[n]
    g=lambda o:s.get(o,0)
    pt=lambda h,l:((g(h)&7)<<16|g(l))&0x7FFFE
    exp=dict(con0=g(0x40),con1=g(0x42),C=pt(0x48,0x4A),D=pt(0x54,0x56),amod=g(0x64),bmod=g(0x62),cmod=g(0x60),dmod=g(0x66),afwm=g(0x44),alwm=g(0x46),adat=g(0x74),bdat=g(0x72),Alo=g(0x52)&0xFFFE)
    got=dict(con0=con0,con1=con1,C=C,D=D,amod=amod,bmod=bmod,cmod=cmod,dmod=dmod,afwm=afwm,alwm=alwm,adat=adat,bdat=bdat,Alo=A&0xFFFE)
    d={k:(hex(exp[k]),hex(got[k])) for k in exp if exp[k]!=got[k]}
    if kind=='LINE' and (con1&1)!=1: d['kind']=kind
    if d: bad+=1; print(n,kind,d)
print("programs",len(progs),"mismatching",bad, "LINE:",[n for (n,k),_ in progs if k=='LINE'])
