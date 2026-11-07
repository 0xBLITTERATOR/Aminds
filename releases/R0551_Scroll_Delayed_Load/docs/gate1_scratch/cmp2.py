import sys
def rd(p):
    d={}
    for l in open(p):
        if l.startswith('F '):
            a=l.split(); d[int(a[1])]=tuple(a[2:])
    return d
def ranges(fs):
    out=[];s=p=None
    for f in fs:
        if s is None: s=p=f
        elif f==p+1: p=f
        else: out.append((s,p)); s=p=f
    if s is not None: out.append((s,p))
    return out
tag=sys.argv[1]; ref=sys.argv[2] if len(sys.argv)>2 else 'base'
G='/home/francesco/aminds-build/r0551-gate0/out/'
for t,g in (('sota','state_of_the_art'),('capri','capricorn_one'),('wb','workbench_13')):
    gold=rd(f'/home/francesco/projects/r0551-wt/golden/{g}/manifest.txt')
    b=rd(f'{G}base_{t}_refexport_new.txt')
    p=rd(f'out/{tag}_{t}_refexport_new.txt')
    df=[f for f in sorted(b) if b[f][0]!=p[f][0]]
    da=[f for f in sorted(b) if b[f][1]!=p[f][1]]
    dt=[f for f in sorted(b) if b[f][2:]!=p[f][2:]]
    print(t,'fields',len(b),'base==golden',sum(gold[f]==b[f] for f in gold),'| frame differs',len(df),'audio',len(da),'other cols',len(dt),'first',df[:1],'last',df[-1:])
    print('   ranges',ranges(df)[:12],'n=',len(ranges(df)))
