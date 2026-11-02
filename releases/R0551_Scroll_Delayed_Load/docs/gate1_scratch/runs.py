import sys
sys.path.insert(0,'/home/francesco/aminds-build/research-capri-line'); sys.path.insert(0,'.')
from ppm2png import rd
from pgm2png import rdp
L0=128.5
S=2.664; X0=148.0
def calib(L,R):
    global S,X0
    X0=float(L); S=(R-L)/256.0
def photo_rows(path, y0, y1, xa, xb, thr=60, minrun=4.6):
    w,h,px=rdp(path); out=[]
    for y in range(y0,y1):
        row=px[y*w:(y+1)*w]
        runs=[]; i=xa
        while i<xb:
            if row[i]<thr:
                j=i
                while j<xb and row[j]<thr: j+=1
                if j-i>=minrun: runs.append((round(L0+(i-X0)/S,1), round((j-i)/S,1)))
                i=j
            else: i+=1
        out.append((y,runs))
    return out
def ours_rows(path, y0, y1, xa, xb, minrun=2):
    w,h,px=rd(path); out=[]
    for y in range(y0,y1):
        row=px[y*w*3:(y+1)*w*3]
        runs=[]; i=xa
        # black = rgb (0,0,0)
        while i<xb:
            if row[i*3:i*3+3]==b'\0\0\0':
                j=i
                while j<xb and row[j*3:j*3+3]==b'\0\0\0': j+=1
                if (j-i)/2>=minrun: runs.append((i/2.0, (j-i)/2.0))
                i=j
            else: i+=1
        out.append((y,runs))
    return out
def blocks(rows):
    res=[]
    for y,r in rows:
        key=tuple((round(a),round(b)) for a,b in r)
        if res and res[-1][2]==key and res[-1][1]==y-1: res[-1][1]=y
        else: res.append([y,y,key])
    return res
if __name__=='__main__':
    kind=sys.argv[1]
    if kind=='photo':
        calib(int(sys.argv[5]),int(sys.argv[6]))
        rows=photo_rows(sys.argv[2],int(sys.argv[3]),int(sys.argv[4]),int(sys.argv[5])+8,int(sys.argv[6])+40)
    else:
        rows=ours_rows(sys.argv[2],int(sys.argv[3]),int(sys.argv[4]),258,768)
    for a,b,k in blocks(rows):
        if k: print(a,b,k)
