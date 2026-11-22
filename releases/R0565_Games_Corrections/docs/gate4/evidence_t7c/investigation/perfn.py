import sys,re,collections,difflib
def load(tag,sym):
    out=[]
    for l in open('attr-%s-%s.txt'%(tag,sym)):
        o,fn,n,ins=l.rstrip('\n').split('\t',3)
        out.append((int(o,16),fn,int(n),re.sub(r'#-?(0x)?[0-9a-f]+','#',ins)))
    return out
sym=sys.argv[3] if len(sys.argv)>3 else 'enter_one_cck.part.0'
a=load(sys.argv[1],sym); b=load(sys.argv[2],sym)
fa=collections.defaultdict(list); fb=collections.defaultdict(list)
for o,fn,n,i in a: fa[fn].append((o,n,i))
for o,fn,n,i in b: fb[fn].append((o,n,i))
def runs(L):
    # contiguous address runs (blocks placed together)
    r=0;prev=None
    for o,_,_ in L:
        if prev is None or o!=prev+4: r+=1
        prev=o
    return r
print('%-26s %5s %5s  %-6s %5s %5s  first-off a/b'%('fn','n_a','n_b','seqeq','runs_a','runs_b'))
for fn in sorted(set(fa)|set(fb),key=lambda f:-len(fa.get(f,[]))):
    x=[i for _,_,i in fa.get(fn,[])]; y=[i for _,_,i in fb.get(fn,[])]
    eq='SAME' if x==y else '%.2f'%difflib.SequenceMatcher(None,x,y,autojunk=False).ratio()
    print('%-26s %5d %5d  %-6s %5d %5d  %x/%x'%(fn,len(x),len(y),eq,runs(fa.get(fn,[])),runs(fb.get(fn,[])),fa[fn][0][0] if fn in fa else 0,fb[fn][0][0] if fn in fb else 0))
