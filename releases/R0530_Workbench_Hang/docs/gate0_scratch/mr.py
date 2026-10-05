import mem,struct
rom=open('rom.bin','rb').read()
class MR(mem.M):
    def L(s,a):
        if a>=0xFC0000: o=a-0xFC0000; return struct.unpack('>I',rom[o:o+4])[0]
        return super().L(a)
    def B(s,a):
        if a>=0xFC0000: return rom[a-0xFC0000]
        return super().B(a)
    def W(s,a):
        if a>=0xFC0000: o=a-0xFC0000; return struct.unpack('>H',rom[o:o+2])[0]
        return super().W(a)
    def str(s,a):
        if a and a>=0xFC0000:
            o=a-0xFC0000; e=rom.index(b'\0',o); return rom[o:e].decode('latin1')
        return super().str(a)
def frame(m,t):
    sp=m.L(t+54); pc=m.L(sp); sr=m.W(sp+4)
    regs=[m.L(sp+6+4*i) for i in range(15)]
    rest=[m.L(sp+66+4*i) for i in range(16)]
    return pc,sr,regs,rest
