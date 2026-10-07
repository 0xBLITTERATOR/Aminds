# scratch: rewrite s/startup-sequence in a COPY of an ADF, same byte size (padded with newlines)
import sys,struct
def L(b,o): return struct.unpack('>I',b[o:o+4])[0]
src,dst,script=sys.argv[1],sys.argv[2],open(sys.argv[3],'rb').read()
d=bytearray(open(src,'rb').read())
def blk(n): return d[n*512:(n+1)*512]
def name(b): n=b[0x1B0]; return bytes(b[0x1B1:0x1B1+n]).decode('latin1')
def h(nm):
    v=len(nm)
    for c in nm.upper(): v=(v*13+ord(c))&0x7ff
    return v%72
def find(dirblk,nm):
    k=L(blk(dirblk),0x18+4*h(nm))
    while k:
        e=blk(k)
        if name(e).upper()==nm.upper(): return k
        k=L(e,0x1F0)
    return 0
cur=find(find(880,'s'),'startup-sequence'); assert cur
e=blk(cur); size=L(e,0x144); blocks=[]
hb=e
while True:
    for j in range(L(hb,8)): blocks.append(L(hb,0x134-4*j))
    ext=L(hb,0x1F8)
    if not ext: break
    hb=blk(ext)
assert len(script)<=size, (len(script),size)
content=script+b'\n'*(size-len(script))
pos=0
for b in blocks:
    n=L(blk(b),0xC)
    d[b*512+0x18:b*512+0x18+n]=content[pos:pos+n]; pos+=n
    d[b*512+0x14:b*512+0x18]=b'\0\0\0\0'
    s=sum(struct.unpack('>128I',blk(b)))&0xffffffff
    d[b*512+0x14:b*512+0x18]=struct.pack('>I',(-s)&0xffffffff)
assert pos==size
open(dst,'wb').write(d)
print("wrote",dst,"startup-sequence",size,"bytes in blocks",blocks)
