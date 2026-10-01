def table(planes=4, sprites=True, ddf=(0x38,0xD0)):
    o=[True]*227
    for c in (1,3,5): o[c]=False
    if sprites:
        for c in range(0x15,0x34,2): o[c]=False
    lo=[0,4,6,2,0,3,5,1]
    for c in range(ddf[0], ddf[1]+8):
        p=lo[(c-ddf[0])%8]
        if p and p<=planes: o[c]=False
    return o
def run(o, gap=0, lines=6):
    # gap = internal clocks between a grant's 2 clocks and next request
    count=0; flag=0; nxt=0; rel=0; grants=0; t=0; res=[]
    for L in range(lines):
        rel=grants=0
        for c in range(227):
            if flag: count=min(3,count+1)
            else: count=0
            flag=0; released=False
            if o[c] and count>=3: count=0; released=True; rel+=1
            if t>=nxt:
                if o[c] and released: grants+=1; nxt=t+2+gap
                else: flag=1
            t+=1
        res.append((rel,grants))
    return res[-1]
for planes in (0,4):
    o=table(planes)
    print('planes',planes,'open',sum(o))
    for gap in (0,1,2,4,8):
        print(' gap',gap,run(o,gap))
def relpos(o, lines=6):
    count=0; flag=0; nxt=0; pos=[]
    for L in range(lines):
        pos=[]
        for c in range(227):
            if flag: count=min(3,count+1)
            else: count=0
            flag=0; released=False
            if o[c] and count>=3: count=0; released=True
            if L*227+c>=nxt:
                if o[c] and released: pos.append(c); nxt=L*227+c+2
                else: flag=1
    return pos
def newm(o,gap,lines=6):
    P=relpos(o); n=0; nxt=0
    for L in range(lines):
        n=0
        for c in P:
            if L*227+c>=nxt: n+=1; nxt=L*227+c+2+gap
    return n
print('--- new machine CPU grants vs Reference, per line')
for planes in (0,4):
    o=table(planes)
    for gap in (0,1,2,4,8,16):
        r=run(o,gap)[1]; n=newm(o,gap)
        print('planes',planes,'gap',gap,'ref',r,'new',n,'rel %.2f'%((n-r)/r))
