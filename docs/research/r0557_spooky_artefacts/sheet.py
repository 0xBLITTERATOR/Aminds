import sys,os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from ppm2png import rd,wr
# usage: out.png cols down x0,y0,x1,y1 files...
out=sys.argv[1]; cols=int(sys.argv[2]); down=int(sys.argv[3]); x0,y0,x1,y1=map(int,sys.argv[4].split(',')); fs=sys.argv[5:]
cw=(x1-x0)//down; ch=(y1-y0)//down; pad=4
rows=(len(fs)+cols-1)//cols
W=cols*(cw+pad); H=rows*(ch+pad)
buf=bytearray(b'\x40\x00\x40'*(W*H))
for n,f in enumerate(fs):
    w,h,px=rd(f); cx=(n%cols)*(cw+pad); cy=(n//cols)*(ch+pad)
    for y in range(ch):
        row=bytearray()
        for x in range(cw):
            o=((y0+y*down)*w+(x0+x*down))*3; row+=px[o:o+3]
        buf[((cy+y)*W+cx)*3:((cy+y)*W+cx+cw)*3]=row
wr(out,W,H,bytes(buf))
