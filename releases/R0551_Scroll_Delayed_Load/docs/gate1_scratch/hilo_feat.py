import sys
sys.path.insert(0,'.')
from pgm2png import rdp
import hilo_read as H
S=534/384.0   # photo px per hires px (top group row 8: 95..629 over 384 hires px)
def photo_feats(ys,x0,xe):
    w,h,px=rdp('ph/hilo.pgm'); out=[]
    s=(xe-x0)/384.0
    for yc in ys:
        r=[sum(px[(yc+d)*w+x] for d in (-1,0,1))/3 for x in range(w)]
        runs=[];i=60
        while i<700:
            if r[i]>120:
                j=i
                while j<700 and r[j]>120: j+=1
                runs.append((i,j)); i=j
            else: i+=1
        runs=[((a-x0)/s,(b-x0)/s) for a,b in runs]
        out.append(runs)
    return out
def ours_feats(tag,ys,x0=258):
    rows=H.ours_group(tag,ys)
    return [[(a-x0,b-x0) for a,b in r if a>=x0] for r in rows]
def feat(runs,mingap=4.2):
    runs=[r for r in runs if r[1]>150]
    gaps=[(runs[i][1],runs[i+1][0]) for i in range(len(runs)-1) if runs[i+1][0]-runs[i][1]>=mingap]
    g=gaps[-1] if gaps else None
    return (round(g[0],1),round(g[1],1)) if g else None, round(runs[-1][1],1)
if __name__=='__main__':
    top=[123,129,135,141,147,153,159,164]; bot=[215,221,227,233,238,244,250,255]
    for name,ys,x0,xe in (('top',top,95,629),('bot',bot,96,629)):
        pf=photo_feats(ys,x0,xe)
        print(name,'photo',[feat(r) for r in pf])
    for tag in ('base','model'):
        print(tag,'top',[feat(r) for r in ours_feats(tag,list(range(66,82,2)))])
        print(tag,'bot',[feat(r) for r in ours_feats(tag,list(range(98,114,2)))])
