# SIMD-more research: board-relevant per-core split from PC samples (host-only instrumentation removed).
# usage: profile_split.py BIN OUTDIR TITLE [tmin tmax]  (windows are 5 s each, label t = 5*(w+1))
import sys,subprocess,collections,glob,re
BIN,OD,TITLE=sys.argv[1:4]
tmin=int(sys.argv[4]) if len(sys.argv)>4 else 0; tmax=int(sys.argv[5]) if len(sys.argv)>5 else 10**9
data={}
for f in glob.glob('%s/%s/p.w*.pcs'%(OD,TITLE)):
    w=int(re.search(r'\.w(\d+)\.pcs',f).group(1)); t=5*(w+1)
    if tmin<=t<=tmax: data[w]={int(a,16):int(n) for a,n in (l.split() for l in open(f))}
pcs=sorted(set().union(*[set(d) for d in data.values()]))
out=subprocess.run(['addr2line','-a','-f','-i','-C','-e',BIN]+['%x'%p for p in pcs],capture_output=True,text=True).stdout.split('\n')
chain={}; i=0; cur=None
while i<len(out):
    l=out[i]
    if l.startswith('0x'): cur=int(l,16); chain[cur]=[]; i+=1; continue
    if not l: i+=1; continue
    chain[cur].append((l,out[i+1].split('/')[-1].split(':')[0] if i+1<len(out) else '')); i+=2
HOSTONLY_FN={'am_line_fnv1a64','den_fnv','rx_fnv1a64','am_machine_line_barriers'}
host=0; core1=collections.Counter(); core0=collections.Counter(); unk=0
for d in data.values():
    for p,n in d.items():
        c=chain.get(p,[])
        if not c or c[0][0]=='??': unk+=n; continue
        names=[f for f,_ in c]; files=[x for _,x in c]
        if 'refexport.c' in files or any(f in HOSTONLY_FN for f in names): host+=n; continue
        outer=names[-1]
        key='%s [%s]'%(c[0][0],c[0][1])
        if outer=='den_replay_range' or (outer in('am_denise_replay','am_denise_continue') ): core1[key]+=n
        else: core0[key]+=n
t1=sum(core1.values()); t0=sum(core0.values()); tot=t0+t1
print('TITLE',TITLE,'windows',len(data),'samples (all)',tot+host+unk,'host-only instrumentation',host,'unattributed',unk)
print('board-relevant: core0(bus+Paula+record)=%d (%.1f%%)  core1(Denise replay)=%d (%.1f%%)'%(t0,100.*t0/tot,t1,100.*t1/tot))
for nm,cn,tt in (('CORE 0 (innermost function, % of core-0 samples)',core0,t0),('CORE 1 Denise replay (% of core-1 samples)',core1,t1)):
    print('--',nm)
    for k,n in cn.most_common(45): print('%6.2f%%  %8d  %s'%(100.0*n/tt,n,k))
# per-file aggregation core 0
fc=collections.Counter()
for k,n in core0.items(): fc[k.split('[')[-1].rstrip(']')]+=n
print('-- core 0 by file'); [print('%6.2f%%  %s'%(100.*n/t0,k)) for k,n in fc.most_common()]
