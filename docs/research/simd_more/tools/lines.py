# usage: lines.py BIN OUTDIR TITLE FUNC...   -> per source line share inside samples whose INNERMOST frame function is one of FUNC (or any frame file:line)
import sys,subprocess,collections,glob,re
BIN,OD,TITLE=sys.argv[1:4]; FN=set(sys.argv[4:])
data={}
for f in glob.glob('%s/%s/p.w*.pcs'%(OD,TITLE)):
    for l in open(f):
        a,n=l.split(); data[int(a,16)]=data.get(int(a,16),0)+int(n)
pcs=sorted(data)
out=subprocess.run(['addr2line','-a','-f','-i','-C','-e',BIN]+['%x'%p for p in pcs],capture_output=True,text=True).stdout.split('\n')
chain={}; i=0; cur=None
while i<len(out):
    l=out[i]
    if l.startswith('0x'): cur=int(l,16); chain[cur]=[]; i+=1; continue
    if not l: i+=1; continue
    chain[cur].append((l,out[i+1].split('/')[-1] if i+1<len(out) else '')); i+=2
cnt=collections.Counter(); tot=0
for p,n in data.items():
    c=chain.get(p,[])
    if c and c[0][0] in FN: cnt[c[0][1]]+=n; tot+=n
print(TITLE,FN,'samples',tot)
for k,n in cnt.most_common(25): print('%6.2f%%  %s'%(100.*n/tot,k))
