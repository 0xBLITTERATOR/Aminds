import sys
from collections import defaultdict
st={}
per=defaultdict(lambda:{'bpl':{}, 'bl':[], 'n58':0,'diw':None})
for l in open(sys.argv[1]):
    if not l.startswith('W'):continue
    p=l.split(); f=int(p[1][2:]); v=int(p[2][2:])
    if p[4] not in ('P','C'): continue
    r,val=p[5].split('='); r=int(r[1:],16); val=int(val,16); st[r]=val
    if 0xe0<=r<=0xee: per[f]['bpl'][r]=val
    if r==0x8e: per[f]['diw']=val
    if r==0x58:
        per[f]['n58']+=1
        d=(st.get(0x54,0)<<16)|st.get(0x56,0); a=(st.get(0x50,0)<<16)|st.get(0x52,0)
        per[f]['bl'].append((v,st.get(0x40),a,d,val))
prev=None
for f in sorted(per):
    P=per[f]; b=P['bpl']
    p4=(b.get(0xec,0)<<16)|b.get(0xee,0)
    clr=[x for x in P['bl'] if x[1]==0x1f0]
    base=clr[0][3] if clr else None
    birds=[x for x in P['bl'] if x[4]==0x402]
    g=defaultdict(list)
    for x in birds:
        if base is None: continue
        rel=(x[3]&0xfffff)-base
        g[x[2]>>11].append(rel//42)
    line=f"{f} nblt={P['n58']} p4={p4:#x} clrbase={base if base is None else hex(base)} sizes={sorted(set(hex(x[4]) for x in P['bl']))[:4]}"
    for k in sorted(g): line+=f" g{k:#x}:{len(g[k])} r{min(g[k])}..{max(g[k])}"
    # visible: this field draws into base, displayed next field with p4' ; compute
    print(line)
