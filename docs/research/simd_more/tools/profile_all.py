# SIMD-more research: whole-binary per-function shares from the R0583 PC samples (or any sampler output of the same format).
# usage: profile_all.py BIN OUTDIR TITLE  -> prints function table (innermost inlined function, and outermost non-inlined caller)
import sys,subprocess,collections,glob,re
BIN,OD,TITLE=sys.argv[1:4]
files=glob.glob('%s/%s/p.w*.pcs'%(OD,TITLE))
data={}
for f in files:
    w=int(re.search(r'\.w(\d+)\.pcs',f).group(1))
    data[w]={int(a,16):int(n) for a,n in (l.split() for l in open(f))}
pcs=sorted(set().union(*[set(d) for d in data.values()]))
out=subprocess.run(['addr2line','-a','-f','-i','-C','-e',BIN]+['%x'%p for p in pcs],capture_output=True,text=True).stdout.split('\n')
chain={}; i=0; cur=None
while i<len(out):
    l=out[i]
    if l.startswith('0x'): cur=int(l,16); chain[cur]=[]; i+=1; continue
    if not l: i+=1; continue
    chain[cur].append((l,out[i+1] if i+1<len(out) else '')); i+=2
inner=collections.Counter(); outer=collections.Counter(); tot=0
for w,d in data.items():
    for p,n in d.items():
        tot+=n; c=chain.get(p,[])
        if not c: inner['??']+=n; outer['??']+=n; continue
        fi,li=c[0]; fo,lo=c[-1]
        inner['%s  %s'%(fi,li.split('/')[-1].split(':')[0])]+=n
        outer['%s  %s'%(fo,lo.split('/')[-1].split(':')[0])]+=n
print('TITLE',TITLE,'windows',len(data),'samples',tot)
for name,cn in (('INNERMOST (inlined callee gets the time)',inner),('OUTERMOST non-inlined function',outer)):
    print('--',name)
    for k,n in cn.most_common(40): print('%6.2f%%  %8d  %s'%(100.0*n/tot,n,k))
