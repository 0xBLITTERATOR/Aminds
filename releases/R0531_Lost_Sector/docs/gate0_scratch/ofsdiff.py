import sys,struct
def L(b,o): return struct.unpack('>I',b[o:o+4])[0]
def S(b,o): return struct.unpack('>i',b[o:o+4])[0]
def rd(p): return open(p,'rb').read()
def name(b): n=b[0x1B0]; return b[0x1B1:0x1B1+min(n,30)].decode('latin1','replace')
def csum_ok(b): return (sum(struct.unpack('>128I',b))&0xffffffff)==0
def desc(b):
    t=L(b,0); st=S(b,0x1FC)
    if t==2 and st==1: return f"ROOT csum_ok={csum_ok(b)} bm_flag={L(b,0x138):08x} bm0={L(b,0x13c)}"
    if t==2 and st==2: return f"DIRHDR name={name(b)!r} key={L(b,4)} parent={L(b,0x1F4)} next_hash={L(b,0x1F0)} csum_ok={csum_ok(b)}"
    if t==2 and st==-3: return f"FILEHDR name={name(b)!r} key={L(b,4)} parent={L(b,0x1F4)} size={L(b,0x144)} next_hash={L(b,0x1F0)} first_data={L(b,0x10)} csum_ok={csum_ok(b)}"
    if t==8: return f"DATA hdr={L(b,4)} seq={L(b,8)} size={L(b,0xC)} next={L(b,0x10)} csum_ok={csum_ok(b)}"
    if t==16: return f"EXT hdr={L(b,0x1F4)} csum_ok={csum_ok(b)}"
    if L(b,0)==0 and sum(b)==0: return "ALLZERO"
    return f"type={t} st={st} (bitmap? csum_ok={csum_ok(b)})"
def h(nm):
    v=len(nm)
    for c in nm.upper(): v=(v*13+ord(c))&0x7ff
    return v%72
a=rd(sys.argv[1]); b=rd(sys.argv[2])
chg=[i for i in range(1760) if a[i*512:(i+1)*512]!=b[i*512:(i+1)*512]]
print("changed blocks:",chg)
for i in chg:
    print(f"  blk {i} (trk {i//11} cyl {i//22} head {(i//11)%2} sec {i%11}):")
    print("     before:",desc(a[i*512:(i+1)*512]))
    print("     after: ",desc(b[i*512:(i+1)*512]))
# root hash table diff
ra=a[880*512:881*512]; rb=b[880*512:881*512]
for s in range(72):
    x=L(ra,0x18+4*s); y=L(rb,0x18+4*s)
    if x!=y: print(f"root slot {s}: {x} -> {y}")
print("hash('A')=",h('A'),"hash('B')=",h('B'),"hash('Disk.info')=",h('Disk.info'),"hash('Shell.info')=",h('Shell.info'))
# root bitmap pointers
print("root bm_flag",hex(L(rb,0x138)),"bm pages",[L(rb,0x13c+4*k) for k in range(25) if L(rb,0x13c+4*k)])
# follow chains of changed slots in after-image
for s in range(72):
    y=L(rb,0x18+4*s); x=L(ra,0x18+4*s)
    if x!=y:
        k=y; chain=[]
        while k and len(chain)<20:
            e=b[k*512:(k+1)*512]; chain.append((k,name(e) if L(e,0)==2 else '?',L(e,0x1F0))); k=L(e,0x1F0)
        print(f"after chain slot {s}:",chain)
        k=x; chain=[]
        while k and len(chain)<20:
            e=a[k*512:(k+1)*512]; chain.append((k,name(e) if L(e,0)==2 else '?',L(e,0x1F0))); k=L(e,0x1F0)
        print(f"before chain slot {s}:",chain)
