import struct,sys
class M:
    def __init__(s,p): s.b=open(p,'rb').read()
    def off(s,a):
        if a<0x80000: return a
        if 0xC00000<=a<0xC80000: return a-0xC00000+0x80000
        raise ValueError(hex(a))
    def L(s,a): o=s.off(a); return struct.unpack('>I',s.b[o:o+4])[0]
    def W(s,a): o=s.off(a); return struct.unpack('>H',s.b[o:o+2])[0]
    def B(s,a): return s.b[s.off(a)]
    def str(s,a):
        if a==0: return None
        try:
            o=s.off(a); e=s.b.index(b'\0',o); return s.b[o:e].decode('latin1')
        except Exception: return '?'
    def bstr(s,bptr):
        a=bptr*4
        if a==0: return None
        o=s.off(a); n=s.b[o]; return s.b[o+1:o+1+n].decode('latin1')
def tasks(m):
    eb=m.L(4); out=[]
    out.append(('RUN',m.L(eb+276)))
    for nm,off in (('READY',406),('WAIT',420)):
        n=m.L(eb+off)
        while m.L(n):
            out.append((nm,n)); n=m.L(n)
    return eb,out
if __name__=='__main__':
    m=M(sys.argv[1]); eb,ts=tasks(m)
    print('ExecBase',hex(eb),'IDNestCnt',m.B(eb+294),'TDNest',m.B(eb+295))
    for st,t in ts:
        nm=m.str(m.L(t+10)); typ=m.B(t+8)
        print(f"{st:5} {t:08X} type={typ} '{nm}' state={m.B(t+15)} sigalloc={m.L(t+18):08X} sigwait={m.L(t+22):08X} sigrecvd={m.L(t+26):08X} sp={m.L(t+54):08X}")
