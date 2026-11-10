import sys,os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from ppm2png import rd
f=sys.argv[1]; ys=[int(a) for a in sys.argv[2:]]
w,h,px=rd(f)
for y in ys:
    row=[px[(y*w+x)*3:(y*w+x)*3+3] for x in range(w)]
    runs=[];s=0
    for x in range(1,w+1):
        if x==w or (row[x]==b'\0\0\0')!=(row[s]==b'\0\0\0'):
            runs.append(('B' if row[s]==b'\0\0\0' else 'c',s,x-s)); s=x
    print(y,' '.join('%s%d+%d'%r for r in runs if r[2]>=2))
