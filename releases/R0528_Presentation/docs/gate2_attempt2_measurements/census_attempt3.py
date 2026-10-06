import struct
O="/home/francesco/scratch_r0528/r2/out/"
def load(n):
    b=open(O+n,"rb").read(); R=512*8
    return [b[i*R:(i+1)*R] for i in range(len(b)//R)]
def rows(fr): return [fr[i*8:(i+1)*8] for i in range(512)]
H=load("state_of_the_art.pict_H.flips"); C=load("state_of_the_art.pict_D8.flips"); AF=load("state_of_the_art.pict_AF.flips"); A=load("state_of_the_art.pict_A.flips")
print(len(H),len(C))
d={i for i in range(len(H)) if H[i]!=C[i]}
print("differing",len(d),"AF vs H",sum(H[i]!=AF[i] for i in range(len(H))),"A vs H",sum(H[i]!=A[i] for i in range(len(H))))
M=[int(l.split()[1])-1 for l in open("/home/francesco/projects/Aminds/releases/R0528_Presentation/docs/gate2_attempt2_measurements/hm.err") if l.startswith("M ")]
S=set(M); N={m+1 for m in M}
print("steps",len(M),"at m",len(d&S),"at m+1",len(d&N),"elsewhere",len(d-S-N),"S&N",len(S&N))
lagH=lagC=newover=0; rmin=999; rmax=-1
for m in sorted(d):
    h,c=rows(H[m]),rows(C[m]); r=[i for i in range(512) if h[i]!=c[i]]; rmin=min(rmin,min(r)); rmax=max(rmax,max(r))
    if m in N:
        h2=rows(H[m-2]); c2=rows(C[m-2])
        if all(h[i]==h2[i] for i in r): lagH+=1
        if all(c[i]==c2[i] for i in r): lagC+=1
    if m in S:
        c1=rows(C[m+1])
        if all(h[i]==c1[i] for i in r): newover+=1
print("m+1 HEAD==own m-2:",lagH,"FormC==own m-2:",lagC,"m: HEAD==C[m+1]:",newover,"rows",rmin,rmax)
