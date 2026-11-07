import sys
sys.path.insert(0,'.')
import runs
cal={1:(151,829,66,330),2:(146,815,74,334),3:(113,817,40,316),4:(125,820,58,330),5:(121,806,84,347)}
def keys_of(rows, rng=(136,382)):
    ks={}
    for y,r in rows:
        for a,b in r:
            if rng[0]<a<rng[1] and 1.9<b<100: ks[(round(a),round(b))]=ks.get((round(a),round(b)),0)+1
    return ks
def match(k,S,ta=3,tw=2):
    return any(abs(k[0]-s[0])<=ta and abs(k[1]-s[1])<=tw for s in S)
def score(tag,n):
    L,R,y0,y1=cal[n]
    runs.calib(L,R)
    P=keys_of(runs.photo_rows(f'out/p{n}.pgm',y0,y1,L+8,R+40))
    # drop rare photo keys (noise): need >=2 rows
    P={k:v for k,v in P.items() if v>=3}
    O=keys_of(runs.ours_rows(f'out/{tag}_t{n}/f001250.ppm',48,150,258,768))
    a=sum(match(k,P) for k in O)/max(1,len(O)); b=sum(match(k,O) for k in P)/max(1,len(P))
    return round(a,2),round(b,2),len(O),len(P)
for tag in sys.argv[1:]:
    print(tag,[ (n,)+score(tag,n) for n in range(1,6)])
