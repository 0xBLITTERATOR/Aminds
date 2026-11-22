"""attr.py <tag> <symbol> : every instruction of <symbol> in g-<tag>.dis attributed to the source function containing its DWARF line (innermost line of the
decoded line table), per src-<tag>'s files. Writes attr-<tag>-<symbol>.txt: one row per instruction: offset, source function, masked instruction."""
import sys,re,bisect,os,collections
tag,symw=sys.argv[1],sys.argv[2]
rows=[]
for l in open('g-%s.lines'%tag,errors='replace'):
    m=re.match(r'^(\S+)\s+(\d+)\s+(0x[0-9a-f]+)',l)
    if m: rows.append((int(m.group(3),16),os.path.basename(m.group(1)),int(m.group(2))))
rows.sort(); addrs=[r[0] for r in rows]
spans={}
d=re.compile(r'^(?:static\s+)?(?:inline\s+)?(?:const\s+)?(?:struct\s+|unsigned\s+|enum\s+)?[A-Za-z_]\w*[\s\*]+\**([A-Za-z_]\w*)\s*\(')
def fspans(fn):
    if fn in spans: return spans[fn]
    out=[]
    for root in ('src-%s/src/machine'%tag,'src-%s/src/hal/rpi4'%tag,'src-%s/include/aminds'%tag,'src-%s/src/cpu'%tag,'src-%s/src'%tag):
        p=os.path.join(root,fn)
        if os.path.exists(p):
            L=open(p,encoding='utf-8',errors='replace').read().split('\n'); i=0
            while i<len(L):
                m=d.match(L[i])
                if not m: i+=1; continue
                j=i
                while j<len(L) and not (L[j].rstrip().endswith(';') or L[j].rstrip().endswith('{') or L[j].strip()=='{'): j+=1
                if j>=len(L) or L[j].rstrip().endswith(';'): i=j+1; continue
                k=j+1
                while k<len(L) and not re.match(r'^}\s*$',L[k]): k+=1
                out.append((i+1,k+1,m.group(1))); i=k+1
            break
    spans[fn]=out; return out
def fn_of(f,n):
    for a,b,name in fspans(f):
        if a<=n<=b: return name
    return '?%s'%f
sym=None;base=0;out=[];cnt=collections.Counter()
for l in open('g-%s.dis'%tag):
    m=re.match(r'^([0-9a-f]+) <(.+)>:$',l)
    if m: sym=m.group(2); base=int(m.group(1),16); continue
    if sym!=symw: continue
    m=re.match(r'^\s*([0-9a-f]+):\t([0-9a-f]{8})\s+(.*)$',l)
    if not m: continue
    a=int(m.group(1),16); k=bisect.bisect_right(addrs,a)-1
    _,f,n=rows[k]; fn=fn_of(f,n)
    ins=re.sub(r'\t// .*$','',m.group(3)).strip()
    mm=re.search(r'([0-9a-f]+) <([^>+]+)(\+0x([0-9a-f]+))?>',ins)
    if mm: ins=ins[:mm.start()]+'T'
    out.append((a-base,fn,n,ins)); cnt[fn]+=1
open('attr-%s-%s.txt'%(tag,symw),'w').write(''.join('%x\t%s\t%d\t%s\n'%r for r in out))
for fn,c in sorted(cnt.items(),key=lambda kv:-kv[1]): print('%6d %s'%(c,fn))
