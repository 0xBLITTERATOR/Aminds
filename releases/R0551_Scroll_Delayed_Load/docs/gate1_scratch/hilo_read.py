import sys
sys.path.insert(0,'.')
from pgm2png import rdp
from ppm2png import rd
def photo_runs(px,w,y,xa,xb,thr):
    runs=[];i=xa
    while i<xb:
        if px[y*w+i]>thr:
            j=i
            while j<xb and px[y*w+j]>thr: j+=1
            runs.append((i,j)); i=j
        else: i+=1
    return runs
def merge(runs,mingap):
    out=[]
    for a,b in runs:
        if out and a-out[-1][1]<mingap: out[-1]=(out[-1][0],b)
        else: out.append((a,b))
    return out
def photo_group(ys,thr=110,mingap=2.2):
    w,h,px=rdp('ph/hilo.pgm')
    rows=[photo_runs(px,w,y,60,700,thr) for y in ys]
    return rows
def ours_group(tag,ys):
    w,h,px=rd(f'out/{tag}_hilo/f001250.ppm')
    rows=[]
    for y in ys:
        r=px[y*w*3:(y+1)*w*3]; lit=[1 if r[i*3:i*3+3]!=b'\0\0\0' else 0 for i in range(w)]
        runs=[];i=0
        while i<w:
            if lit[i]:
                j=i
                while j<w and lit[j]: j+=1
                runs.append((i,j)); i=j
            else: i+=1
        rows.append(runs)
    return rows
if __name__=='__main__':
    pt=[123,129,135,141,146,152,158,164]
    pb=[215,221,227,233,238,244,250,255]
    for name,ys in (('top',pt),('bot',pb)):
        print('PHOTO',name)
        for y,r in zip(ys,photo_group(ys)):
            m=merge(r,2.0)
            print(y,[(a,b) for a,b in m][-6:], 'first',r[0] if r else None)
