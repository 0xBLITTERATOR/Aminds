# Attribute sampled PCs (r0553_probe SAMPLE mode) through addr2line -f -i (inline chains) to Denise paths.
import sys,subprocess,collections,glob,os
BIN=sys.argv[1]; files=sys.argv[2:]
pcs=set()
data={}
for f in files:
    d={}
    for l in open(f):
        a,n=l.split(); d[int(a,16)]=int(n); pcs.add(int(a,16))
    data[f]=d
pcs=sorted(pcs)
out=subprocess.run(['addr2line','-a','-f','-i','-e',BIN]+['%x'%p for p in pcs],capture_output=True,text=True).stdout.split('\n')
chain={}; cur=None; i=0
while i<len(out):
    l=out[i]
    if l.startswith('0x'):
        cur=int(l,16); chain[cur]=[]; i+=1; continue
    if l=='' : i+=1; continue
    fn=l; loc=out[i+1] if i+1<len(out) else ''
    chain[cur].append((fn,loc)); i+=2
def classify(p):
    c=chain.get(p,[])
    if not c or c[0][0]=='??': return ('<outside binary>','',None)
    den=[(fn,loc) for fn,loc in c if 'am_denise.c' in loc]
    if not den: return ('<not Denise> '+c[-1][0],'',None)
    inner=den[0]
    return (inner[0], inner[1].split('am_denise.c:')[-1].split(' ')[0], c[-1][0])
for f in files:
    d=data[f]; tot=sum(d.values())
    byfn=collections.Counter(); byline=collections.Counter(); notden=collections.Counter()
    for p,n in d.items():
        fn,line,top=classify(p)
        if fn.startswith('<'):
            notden[fn]+=n
        else:
            byfn[fn]+=n; byline[(fn,int(line) if line.isdigit() else 0)]+=n
    den=sum(byfn.values())
    print('== %s  samples %d  Denise %d (%.1f%% of all)'%(os.path.basename(f),tot,den,100*den/tot))
    for fn,n in byfn.most_common(): print('   %-26s %6d  %5.1f%% of Denise'%(fn,n,100*n/den))
    print('   top lines (am_denise.c of the scratch worktree):')
    for (fn,ln),n in byline.most_common(25): print('     %-22s :%-5d %6d %5.1f%%'%(fn,ln,n,100*n/den))
    print('   not Denise (top 8):')
    for fn,n in notden.most_common(8): print('     %-40s %6d %5.1f%%'%(fn,n,100*n/tot))
