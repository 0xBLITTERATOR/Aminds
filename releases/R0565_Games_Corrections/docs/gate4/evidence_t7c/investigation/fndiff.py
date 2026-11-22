import sys,re,difflib
def load(tag,sym='enter_one_cck.part.0'):
    out=[]
    for l in open('attr-%s-%s.txt'%(tag,sym)):
        o,fn,n,ins=l.rstrip('\n').split('\t',3)
        out.append((int(o,16),fn,re.sub(r'#-?(0x)?[0-9a-f]+','#',ins)))
    return out
a=load(sys.argv[1]); b=load(sys.argv[2]); pat=re.compile(sys.argv[3])
sm=difflib.SequenceMatcher(None,[i[2] for i in a],[i[2] for i in b],autojunk=False)
for t,i1,i2,j1,j2 in sm.get_opcodes():
    if t=='equal': continue
    fa={a[i][1] for i in range(i1,i2)}; fb={b[j][1] for j in range(j1,j2)}
    if any(pat.search(f) for f in fa|fb):
        print(t, '%s: %s'%(sys.argv[1],' ; '.join('%x %s %s'%(a[i][0],a[i][1],a[i][2]) for i in range(i1,i2))), '||', '%s: %s'%(sys.argv[2],' ; '.join('%x %s %s'%(b[j][0],b[j][1],b[j][2]) for j in range(j1,j2))))
