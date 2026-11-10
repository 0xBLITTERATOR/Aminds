import sys,os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from ppm2png import rd
a=rd(sys.argv[1]);b=rd(sys.argv[2]);w,h,pa=a;pb=b[2]
xs=[];ys=[];n=0
for y in range(h):
    ra=pa[y*w*3:(y+1)*w*3]; rb=pb[y*w*3:(y+1)*w*3]
    if ra!=rb:
        for x in range(w):
            if ra[x*3:x*3+3]!=rb[x*3:x*3+3]: n+=1;xs.append(x);ys.append(y)
print(sys.argv[1].split('/')[-1],n,(min(xs),max(xs),min(ys),max(ys)) if n else '')
