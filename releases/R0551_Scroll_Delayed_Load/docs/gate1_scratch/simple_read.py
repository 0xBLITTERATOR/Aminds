import sys
sys.path.insert(0,'/home/francesco/aminds-build/r0551-gate1rev')
from osc import *
from ppm2png import rd
def photo_edges(name,ya,yb,xa=85,xb=330):
    w,h,px=photo(name); out=[]
    for y in range(ya,yb):
        r=prow(w,px,y,1)
        if r[60]>70: out.append((y,None)); continue      # a red line row
        lit=sorted(r[150:400])[-6]; thr=28+0.5*(lit-28)
        e=None
        for x in range(xa,xb):
            if r[x]>thr and r[x+1]>thr and r[x+2]>thr: e=x;break
        out.append((y,e if lit>60 else None))
    return out
def groups(vals,minrun=4):
    """run-length group consecutive rows with edge within 1.5 px; return (y0,y1,median)"""
    g=[];cur=[]
    for y,e in vals:
        if e is None: continue
        if cur and abs(e-cur[-1][1])<=1.6 and y-cur[-1][0]<=3: cur.append((y,e))
        else:
            if len(cur)>=minrun: g.append(cur)
            cur=[(y,e)]
    if len(cur)>=minrun: g.append(cur)
    return [(c[0][0],c[-1][0],sorted(e for _,e in c)[len(c)//2]) for c in g]
if __name__=='__main__':
    t=sys.argv[1]
    print(t,[ (a,b,e) for a,b,e in groups(photo_edges(t,372,655))])
