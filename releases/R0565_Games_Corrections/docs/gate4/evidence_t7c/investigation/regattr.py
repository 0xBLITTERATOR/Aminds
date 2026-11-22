import sys,re,difflib,collections
def load(tag,sym=sys.argv[2] if len(sys.argv)>2 else "enter_one_cck.part.0"):
    out=[]
    for l in open('attr-%s-%s.txt'%(tag,sym)):
        o,fn,n,ins=l.rstrip('\n').split('\t',3)
        out.append((int(o,16),fn,re.sub(r'#-?(0x)?[0-9a-f]+','#',ins)))
    return out
a=load(sys.argv[3] if len(sys.argv)>3 else 'base'); b=load(sys.argv[1])
sm=difflib.SequenceMatcher(None,[i[2] for i in a],[i[2] for i in b],autojunk=False)
ca=collections.Counter(); cb=collections.Counter(); n=0
for t,i1,i2,j1,j2 in sm.get_opcodes():
    if t=='equal': continue
    n+=1
    for i in range(i1,i2): ca[a[i][1]]+=1
    for j in range(j1,j2): cb[b[j][1]]+=1
print('differing regions: %d; instructions in them: base %d, other %d'%(n,sum(ca.values()),sum(cb.values())))
for fn in sorted(set(ca)|set(cb),key=lambda f:-(ca[f]+cb[f])): print('   %-28s base %4d   other %4d'%(fn,ca[fn],cb[fn]))
