#!/usr/bin/env python3
"""R0558 Gate 0: per-window core-0 table from the all-P K capture [CK] P lines (R0555 sitting 2026-11-14)."""
import re,sys
P=re.compile(r"^\[CK\] (\d+) P n=(\d+) lines=(\d+) cyc=(\d+) ticks=(\d+) tmed=(\d+) tp95=(\d+) tmax=(\d+) ev=(\d+)/(\d+)/(\d+)/(\d+)/(\d+)/(\d+) fq=\d+/\d+ ww=\d+/\d+ mw=\d+/\d+ sw=(\d+)/(\d+) lag=(\d+)/(\d+) wk=(\d+)")
ONE=re.compile(r"^\[CK\] (\d+) 1 rp=(\d+) bt=(\d+) bc=(\d+)")
raw=open(sys.argv[1],"rb").read().replace(b"\0",b"").replace(b"\r",b"").decode("latin-1").split("\n")
one={}
for l in raw:
    m=ONE.match(l)
    if m: one[int(m.group(1))]=int(m.group(4))/int(m.group(2))
print("  t  cyc/ln  inst/ln  IPC  L1Iref  brmis  L1Dref  tmed  tp95   tmax   sw_tk  lag(avg/max)  wk    D1")
for l in raw:
    m=P.match(l)
    if not m: continue
    g=[int(x) for x in m.groups()]
    t,n,ln,cyc,tk,tmed,tp95,tmax,i,l1i,l1a,bm,bp,l1d,swn,swt,lagS,lagM,wk=g
    print("%4d %7.0f %8.0f %5.2f %6.1f %6.1f %6.1f %6d %6d %6d %6d %6.1f/%-3d %7d %6.0f"%(t,cyc/ln,i/ln,i/cyc,l1i/ln,bm/ln,l1d/ln,tmed,tp95,tmax,swt,lagS/max(n,1),lagM,wk,one.get(t,0)))
