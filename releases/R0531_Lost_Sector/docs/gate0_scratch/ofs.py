import sys,struct
def L(b,o): return struct.unpack('>I',b[o:o+4])[0]
def S(b,o): return struct.unpack('>i',b[o:o+4])[0]
class Disk:
    def __init__(s,p): s.d=open(p,'rb').read()
    def blk(s,n): return s.d[n*512:(n+1)*512]
def csum_ok(b,data=False):
    t=sum(struct.unpack('>128I',b))&0xffffffff
    return t==0
def bm_ok(b):
    t=sum(struct.unpack('>128I',b))&0xffffffff
    return t==0
def name(b): n=b[0x1B0]; return b[0x1B1:0x1B1+n].decode('latin1')
def h(nm):
    v=len(nm)
    for c in nm.upper(): v=(v*13+ord(c))&0x7ff
    return v%72
def walk(D,report):
    used=set([880]); errs=[]
    root=D.blk(880)
    def dirwalk(bn,path,depth=0):
        b=D.blk(bn)
        for i in range(72):
            k=L(b,0x18+4*i)
            seen=0
            while k:
                if k in used and k!=880: errs.append(f'{path}: block {k} referenced twice')
                if k>=1760: errs.append(f'{path}: slot {i} points outside the disk ({k})'); break
                used.add(k)
                e=D.blk(k)
                t=L(e,0); st=S(e,0x1FC); nm=name(e)
                ok=csum_ok(e)
                if not ok: errs.append(f'{path}/{nm} hdr {k} bad checksum')
                if L(e,4)!=k: errs.append(f'{path}/{nm} hdr {k} header_key {L(e,4)}')
                if L(e,0x1F4)!=bn: errs.append(f'{path}/{nm} parent {L(e,0x1F4)} != {bn}')
                if h(nm)!=i: errs.append(f'{path}/{nm} in hash slot {i}, expected {h(nm)}')
                if st==2:
                    report(f'DIR  {path}/{nm} hdr={k}')
                    dirwalk(k,path+'/'+nm,depth+1)
                elif st==-3:
                    size=L(e,0x144); blocks=[]; hb=e; hk=k
                    while True:
                        hs=L(hb,8)
                        for j in range(hs): blocks.append(L(hb,0x134-4*j))
                        ext=L(hb,0x1F8)
                        if not ext: break
                        used.add(ext); hb=D.blk(ext)
                        if not csum_ok(hb): errs.append(f'{path}/{nm} ext {ext} bad checksum')
                    tot=0
                    first=L(e,0x10)
                    if blocks and first!=blocks[0]: errs.append(f'{path}/{nm} first_data {first} != {blocks[0]}')
                    for q,db in enumerate(blocks):
                        used.add(db); x=D.blk(db)
                        if L(x,0)!=8 or L(x,4)!=k or L(x,8)!=q+1 or not csum_ok(x):
                            errs.append(f'{path}/{nm} data {db}: type {L(x,0)} key {L(x,4)} seq {L(x,8)} ok={csum_ok(x)}')
                        tot+=L(x,0xC)
                        nx=L(x,0x10); exp=blocks[q+1] if q+1<len(blocks) else 0
                        if nx!=exp: errs.append(f'{path}/{nm} data {db} next {nx} != {exp}')
                    need=(size+487)//488
                    if tot!=size or need!=len(blocks): errs.append(f'{path}/{nm} hdr {k}: byte_size {size}, sum data_size {tot}, blocks {len(blocks)} (need {need})')
                    report(f'FILE {path}/{nm} hdr={k} size={size} nblk={len(blocks)} sumds={tot} blocks={blocks[:3]}..{blocks[-2:] if blocks else ""}')
                else: errs.append(f'{path}/{nm} {k} type {t} sec {st}')
                k=L(e,0x1F0); seen+=1
                if seen>200: errs.append('chain loop'); break
    dirwalk(880,'')
    # bitmap
    bmf=S(root,0x138); pages=[L(root,0x13C+4*i) for i in range(25) if L(root,0x13C+4*i)]
    for p in pages: used.add(p)
    free=set()
    for pi,p in enumerate(pages):
        b=D.blk(p)
        if not bm_ok(b): errs.append(f'bitmap {p} bad checksum')
        for i in range(127):
            w=L(b,4+4*i)
            for j in range(32):
                n=2+(pi*127+i)*32+j
                if n<1760 and (w>>j)&1: free.add(n)
    allblk=set(range(2,1760))
    marked_used=allblk-free
    return used,marked_used,errs,bmf,pages
if __name__=='__main__':
    D=Disk(sys.argv[1]); verbose=len(sys.argv)>2
    used,mu,errs,bmf,pages=walk(D,(print if verbose else (lambda s:None)))
    print('bm_flag',bmf,'bitmap pages',pages,'root csum ok',csum_ok(D.blk(880)))
    print('errors:'); [print(' ',e) for e in errs]
    print('allocated in tree but FREE in bitmap:',sorted(used-mu-{0,1}))
    print('USED in bitmap but not in tree:',sorted(mu-used))
