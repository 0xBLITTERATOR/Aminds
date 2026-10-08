import sys, itertools
S='/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/'
sys.path.insert(0,S)
import a64
tag='i'
lay={k:int(v) for k,v in (l.strip().split('=') for l in open(S+'lay-i.txt'))}
nm={}
for l in open(S+'i.nm'):
    p=l.split()
    if len(p)==4: nm[p[3]]=int(p[0],16)
gm=nm['g_machine.lto_priv.0']; den=gm+lay['den_off']
ins=a64.load(S+'i.dis','am_denise_replay.isra.0')
for k,cur in itertools.product((0,1),(0,1)):
    # x19 = den ; x22 = den+4096 ; [x22+3744] = den_cur at den+7840
    cpu=a64.run(ins,0x9f580,[],stop=0x9fa18,regs={0:3672,1:k,19:den,22:den+4096},loadval={den+4096+3744:cur})
    # coverage of the three destination ranges
    w={}
    for kind,a,sz in cpu.mem:
        if kind.startswith('st'):
            for b in range(a,a+sz): w[b]=w.get(b,0)+1
    base=den+lay['ring']+k*lay['ring_stride']
    ok=all(w.get(b,0)==1 for b in range(base+lay['row_colour'],base+lay['row_colour']+1824)) and all(w.get(b,0)==1 for b in range(base+lay['row_code'],base+lay['row_code']+912)) and all(w.get(b,0)==1 for b in range(base+lay['row_spr'],base+lay['row_spr']+912))
    mis=sum(1 for kind,a,sz in cpu.mem if kind in('ldr','str') and sz==8 and a%8)
    print('i: Denise 3 copies inline, ring%d cur%d: %d instructions executed (region 0x9f580..0x9fa18 incl. ~50 non-copy), dest bytes covered once: %s'%(k,cur,cpu.count,ok))
