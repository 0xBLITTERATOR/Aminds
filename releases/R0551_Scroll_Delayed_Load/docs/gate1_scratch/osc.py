import sys
sys.path.insert(0,'.')
from pgm2png import rdp
from ppm2png import rd
import math
def photo(name):
    w,h,px=rdp(f'ph/{name}.pgm'); return w,h,px
def prow(w,px,y,d=1):
    return [sum(px[(y+k)*w+x] for k in range(-d,d+1))/(2*d+1) for x in range(w)]
def peaks(r,xa,xb,thr):
    out=[];i=xa
    while i<xb:
        if r[i]>thr:
            j=i; s=0;t=0
            while j<xb and r[j]>thr: s+=r[j]*j; t+=r[j]; j+=1
            out.append(s/t); i=j
        else: i+=1
    return out
def fit(peaklist):
    # regression of peak position vs integer index (consecutive peaks)
    idx=[0]; 
    for k in range(1,len(peaklist)):
        d=peaklist[k]-peaklist[k-1]; idx.append(idx[-1]+round(d/5.55))
    n=len(idx); mx=sum(idx)/n; my=sum(peaklist)/n
    b=sum((i-mx)*(p-my) for i,p in zip(idx,peaklist))/sum((i-mx)**2 for i in idx)
    a=my-b*mx
    return a,b,idx

def ours_bits(tag,test,line,lo=380,hi=456):
    w,h,px=rd(f'out/{tag}_{test}/f001250.ppm')
    r=px[line*w*3:(line+1)*w*3]
    # lores pixel i = frame x 2i, 2i+1 ; lit = blue>0 and not pure red
    s=''
    for i in range(lo,hi):
        a=r[(2*i)*3:(2*i)*3+3]; b=r[(2*i+1)*3:(2*i+1)*3+3]
        lit=[1 if (c[2]>0) else 0 for c in (a,b)]
        s+= 'x' if lit[0] and lit[1] else ('h' if lit[0] or lit[1] else '.')
    return s
def photo_bits(name,y,x0,S,p0=129,lo=380,hi=456,thr=None,d=1):
    w,h,px=photo(name); r=prow(w,px,y,d)
    s=''
    for i in range(lo,hi):
        x=x0+(i-p0)*S
        a=int(round(x-0.9)); b=int(round(x+0.9))
        if b>=w-1: s+=' '; continue
        v=sum(r[a:b+1])/(b-a+1)
        s+= 'x' if v>thr else '.'
    return s

def photo_anoms(name,y,x0,S,umin=400,umax=452,d=0,thr_range=(300,900),p0=129):
    """anomalous runs (width >= 1.6 lores px) in the photo row y, as (u_start, width_lores, 'L'|'D')"""
    w,h,px=photo(name); r=prow(w,px,y,d)
    lo=min(r[thr_range[0]:thr_range[1]]); hi=max(r[thr_range[0]:thr_range[1]]); thr=(lo+hi)/2
    xa=int(x0+(umin-p0-2)*S); xb=min(w-2,int(x0+(umax-p0+1)*S))
    cr=[]
    for x in range(xa,xb):
        a,b=r[x],r[x+1]
        if (a-thr)*(b-thr)<0: cr.append((x+(thr-a)/(b-a), b>a))   # rising: dark->lit
    out=[]
    for k in range(len(cr)-1):
        wd=(cr[k+1][0]-cr[k][0])/S
        if wd>=1.6:
            lit=cr[k][1]   # after a rising edge the run is lit
            u=p0+0.5+(cr[k][0]-x0)/S
            out.append((round(u,1),round(wd,1),'L' if lit else 'D'))
    return out
def ours_anoms(tag,test,line,umin=400,umax=452):
    w,h,px=rd(f'out/{tag}_{test}/f001250.ppm')
    r=px[line*w*3:(line+1)*w*3]
    bits=[1 if r[(2*i)*3+2]>0 else 0 for i in range(umin-2,umax+3)]
    out=[];i=0
    while i<len(bits):
        j=i
        while j<len(bits) and bits[j]==bits[i]: j+=1
        if j-i>=2 and umin<=i+umin-2<=umax: out.append((i+umin-2,j-i,'L' if bits[i] else 'D'))
        i=j
    return out

def cross(r,thr,xa,xb):
    cr=[]
    for x in range(xa,xb):
        a,b=r[x],r[x+1]
        if (a-thr)*(b-thr)<0: cr.append((x+(thr-a)/(b-a),b>a))
    return cr
def band_anoms(name,ya,yb,xa=900,xb=992,wmin=4.9,wmax=7.0,lat=(300,900)):
    """rows with exactly one anomalous run (width wmin..wmax photo px) in [xa,xb]; grouped by consecutive rows"""
    w,h,px=photo(name); rows=[]
    for y in range(ya,yb):
        r=prow(w,px,y,0); lo=min(r[lat[0]:lat[1]]); hi=max(r[lat[0]:lat[1]]); thr=(lo+hi)/2
        c=cross(r,thr,xa,xb)
        an=[(c[i][0],c[i+1][0]-c[i][0],'L' if c[i][1] else 'D') for i in range(len(c)-1) if wmin<=c[i+1][0]-c[i][0]<=wmax]
        # a lattice has widths ~2.3-3.4 ; 5.0-6.5 => double
        if len(an)==1: rows.append((y,an[0]))
    groups=[]
    for y,a in rows:
        if groups and y-groups[-1][-1][0]<=1 and abs(a[0]-groups[-1][-1][1][0])<2.5 and a[2]==groups[-1][-1][1][2]: groups[-1].append((y,a))
        else: groups.append([(y,a)])
    return [(g[0][0],g[-1][0],round(sum(a[0] for _,a in g)/len(g),1),g[0][1][2],len(g)) for g in groups]

def band_clusters(name,ya,yb,xa=925,xb=995,wmin=4.8,wmax=7.2,minrows=2):
    w,h,px=photo(name); rows={}
    for y in range(ya,yb):
        r=prow(w,px,y,0); lo=min(r[300:900]); hi=max(r[300:900]); thr=(lo+hi)/2
        c=cross(r,thr,xa-8,xb)
        for i in range(len(c)-1):
            wd=c[i+1][0]-c[i][0]
            if wmin<=wd<=wmax and xa<=c[i][0]<=xb: rows.setdefault(y,[]).append((c[i][0],'L' if c[i][1] else 'D'))
    # cluster: link (y,x,pol) to previous row's anomaly with |dx|<=2.5 and same polarity
    clusters=[]
    active=[]
    for y in sorted(rows):
        new=[]
        for (x,p) in rows[y]:
            for cl in active:
                if cl['last']==y-1 and cl['pol']==p and abs(cl['x']-x)<=2.5:
                    cl['ys'].append(y); cl['xs'].append(x); cl['last']=y; cl['x']=x; new.append(cl); break
            else:
                cl={'ys':[y],'xs':[x],'pol':p,'last':y,'x':x}; clusters.append(cl); new.append(cl)
        active=new+[c for c in active if c['last']==y]
    out=[(c['ys'][0],c['ys'][-1],round(sum(c['xs'])/len(c['xs']),1),c['pol']) for c in clusters if len(c['ys'])>=minrows]
    return out
