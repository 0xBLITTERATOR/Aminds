import glob,re,collections
V=['p0','pgro','pcoll1','pcoll2','psprn','psprq','pneon','pall']
D={}
for f in glob.glob('proto/*.w0.txt'):
    m=re.match(r'proto/(\w+)\.r(\d)\.(spooky|capri)\.w0\.txt',f)
    kv={l.split()[0]:l.split()[1] for l in open(f).read().split('\n')[1:] if l}
    ns=int(kv['replay_ticks'])/int(kv['replays'])/24e6*1e9
    wall=float(open(f).readline().split()[5])
    D[(m.group(1),m.group(3),int(m.group(2)))]=(ns,wall)
print('%-8s %22s %22s %22s %22s'%('variant','Spooky t65-95 ns/line','vs p0','Capri t185-200 ns/line','vs p0'))
for v in V:
    row=[]
    for t in ('spooky','capri'):
        xs=[D[(v,t,r)][0] for r in (1,2) if (v,t,r) in D]
        b=[D[('p0',t,r)][0] for r in (1,2) if ('p0',t,r) in D]
        if xs and b:
            m=sum(xs)/len(xs); mb=sum(b)/len(b)
            row+=['%8.0f (r1 %5.0f r2 %5.0f)'%(m,xs[0],xs[-1]),'%+21.1f%%'%(100*(m/mb-1))]
        else: row+=['-','-']
    print('%-8s %22s %22s %22s %22s'%(v,*row))
