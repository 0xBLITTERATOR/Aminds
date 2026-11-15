#!/usr/bin/env python3
"""R0559 Gate 0: from two line profiles (R0555's lineprof.patch: 'serial t_close cumD d vpos eof' per closed line, host ns), the per-field core-0 cost
c = a field's wall time minus Denise's replay time, in ns per line, summarised per stretch of the demo (t = field / 50), base against candidate.
usage: lp_summ.py base.lp cand.lp [stretches: name:from:to ...]   (fields = t*50)"""
import sys
def fields(path):
    rows=[]
    for ln in open(path):
        p=ln.split(); rows.append((int(p[0]),int(p[1]),int(p[2]),int(p[3]),int(p[4]),int(p[5])))
    rows.sort(); out=[]; cc=cd=n=0; started=False
    for i in range(1,len(rows)):
        s,t,cum,d,vp,eof=rows[i]; ps,pt,pcum=rows[i-1][0],rows[i-1][1],rows[i-1][2]
        if s!=ps+1: continue
        c=(t-pt)-(cum-pcum)
        if started: cc+=c; cd+=d; n+=1
        if eof:
            if started and n: out.append((cc/n,cd/n,n))
            cc=cd=n=0; started=True
    return out
a=fields(sys.argv[1]); b=fields(sys.argv[2])
st=[("all",5,None)]
for x in sys.argv[3:]:
    nm,f,t=x.split(':'); st.append((nm,float(f),float(t)))
def avg(v,f,t):
    lo=int(f*50); hi=len(v) if t is None else min(len(v),int(t*50))
    s=[x[0] for x in v[lo:hi]]; d=[x[1] for x in v[lo:hi]]
    return (sum(s)/len(s), sum(d)/len(d), len(s)) if s else (0,0,0)
print("fields base %d cand %d"%(len(a),len(b)))
print("%-22s %10s %10s %8s | %10s (Denise, both)"%("stretch","base c","cand c","change","d ns/line"))
for nm,f,t in st:
    ca,da,na=avg(a,f,t); cb,db,nb=avg(b,f,t)
    if na: print("%-22s %10.0f %10.0f %+7.1f%% | %10.0f / %.0f  (%d fields)"%(nm if t is None else "%s %g-%g"%(nm,f,t),ca,cb,100*(cb-ca)/ca,da,db,na))
