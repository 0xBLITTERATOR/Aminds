import sys,struct
def L(b,o): return struct.unpack('>I',b[o:o+4])[0]
def rd(p): return open(p,'rb').read()
def date(b,o): return (L(b,o),L(b,o+4),L(b,o+8))
def name(b,o=0x1B0): n=b[o]; return b[o+1:o+1+min(n,30)].decode('latin1','replace')
a=rd(sys.argv[1]); b=rd(sys.argv[2])
for blk in map(int,sys.argv[3:]):
    x=a[blk*512:(blk+1)*512]; y=b[blk*512:(blk+1)*512]
    diffs=[(i*4,L(x,i*4),L(y,i*4)) for i in range(128) if L(x,i*4)!=L(y,i*4)]
    print(f"blk {blk}: {len(diffs)} longs differ at offsets {[hex(d[0]) for d in diffs][:40]}")
    for off,u,v in diffs[:40]:
        tag={0x0:'type/csum',0x14:'checksum',0x144:'byte_size',0x148:'comment_len',0x1a4:'days',0x1a8:'mins',0x1ac:'ticks',0x1b0:'name',0x1f0:'hash_chain',0x1f4:'parent',0x1f8:'extension',0x1fc:'sec_type',0x138:'bm_flag',0x13c:'bm0',0xc:'data_size',0x10:'first/next'}.get(off,'')
        print(f"    {off:#06x} {tag:12s} {u:#010x} -> {v:#010x}")
for nm,img in (('orig',a),('after',b)):
    r=img[880*512:881*512]
    print(nm,"root dates: alter",date(r,0x1a4),"diskname",name(r,0x1b0),"creation",date(r,0x1d8))
    for blk in map(int,sys.argv[3:]):
        e=img[blk*512:(blk+1)*512]
        if L(e,0)==2: print(f"   {nm} hdr {blk} {name(e)!r} date {date(e,0x1a4)} prot {L(e,0x140):#x} comment_len {e[0x148]}")
