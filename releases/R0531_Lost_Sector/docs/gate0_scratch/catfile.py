import sys,struct
def L(b,o): return struct.unpack('>I',b[o:o+4])[0]
d=open(sys.argv[1],'rb').read()
def blk(n): return d[n*512:(n+1)*512]
def name(b): n=b[0x1B0]; return b[0x1B1:0x1B1+n].decode('latin1')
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
cur=880
for part in sys.argv[2].split('/'):
    cur=find(cur,part)
    if not cur: print("not found",part); sys.exit(1)
e=blk(cur); size=L(e,0x144); blocks=[]
hb=e
while True:
    for j in range(L(hb,8)): blocks.append(L(hb,0x134-4*j))
    ext=L(hb,0x1F8)
    if not ext: break
    hb=blk(ext)
data=b''.join(blk(b)[0x18:0x18+L(blk(b),0xC)] for b in blocks)
print(f"# hdr={cur} size={size} blocks={blocks}")
sys.stdout.write(data.decode('latin1'))
