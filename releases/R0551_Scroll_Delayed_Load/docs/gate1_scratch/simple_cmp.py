import sys
sys.path.insert(0,'/home/francesco/aminds-build/r0551-gate1rev')
from simple_read import *
def ours_group_edges(tag,t,first_line,n=16):
    w,h,px=rd(f'out/{tag}_{t}/f001250.ppm'); res=[]
    for k in range(n):
        # group k: lines first_line+3 + 6*(k-1) .. +5 for k>=1 ; k=0 : first_line .. first_line+2
        if k==0: lines=range(first_line,first_line+3)
        else: lines=range(first_line+3+6*(k-1),first_line+3+6*(k-1)+6)
        es=[]
        for y in lines:
            r=px[y*w*3:(y+1)*w*3]
            e=None
            for i in range(w):
                c=r[i*3:i*3+3]
                if c[2]>0 and c!=b'\xff\x00\x00' and c!=b'\x00\x00\x00': e=i;break
            if e is not None: es.append(e)
        res.append(sorted(es)[len(es)//2] if es else None)
    return res
def photo_group_edges(t,ya,yb,n=16):
    g=groups(photo_edges(t,ya,yb))
    # merge adjacent groups with equal edge (the red line row splits a group): same value within 1.6
    m=[]
    for a,b,e in g:
        if m and abs(m[-1][2]-e)<=1.6 and a-m[-1][1]<=8: m[-1]=(m[-1][0],b,e)
        else: m.append((a,b,e))
    return m
if __name__=='__main__':
    t=sys.argv[1]
    for name,ya,yb,fl,unit in (('lores',55,340,0x30,2),('hires',372,655,0xA0,1)):
        pg=photo_group_edges(t,ya,yb)
        pe=[e for a,b,e in pg]
        print(t,name,'photo groups',len(pg),pe)
        for tag in ('base','model'):
            oe=ours_group_edges(tag,t,fl)
            print('   ',tag,oe)
