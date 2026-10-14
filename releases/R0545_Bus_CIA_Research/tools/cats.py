#!/usr/bin/env python3
# r0545 scratch: category table from a samples file. usage: cats.py samples exe
import sys, subprocess, collections, re, json
sf, exe = sys.argv[1], sys.argv[2]
base=None; pcs=[]
for l in open(sf):
    if l.startswith('M '):
        p=l.split()
        if base is None and l.rstrip().endswith(exe.split('/')[-1]) and ' 00000000 ' in l: base=int(p[1].split('-')[0],16)
    elif l.startswith('S '): pcs.append(int(l[2:],16))
offs=collections.Counter(pc-base for pc in pcs); uniq=sorted(offs)
out=subprocess.run(['addr2line','-a','-f','-i','-C','-e',exe]+[hex(o) for o in uniq],capture_output=True,text=True).stdout.split('\n')
info={}; cur=None; i=0
while i<len(out):
    l=out[i]
    if re.fullmatch(r'0x[0-9a-f]+',l): cur=int(l,16); info[cur]=[]; i+=1
    elif l=='': i+=1
    else: info[cur].append((l,out[i+1] if i+1<len(out) else '')); i+=2
def fileline(loc):
    m=re.match(r'(.*):(\d+|\?)',loc); 
    if not m: return ('?',0)
    f=m.group(1).split('/')[-1]; n=int(m.group(2)) if m.group(2).isdigit() else 0
    return (f,n)
cat=collections.Counter(); fn=collections.Counter(); chip_lines=collections.Counter()
BUS_FILES={'am_bus.c':'bus (grant loop, arbitration, records)','am_memory.c':'memory/bus path','am_timing.c':'timing tick','am_machine.c':'machine step/glue','am_cpu.c':'68000 core','am_drive.c':'drive','am_paula.c':'Paula output','am_denise.c':'Denise','bench_bus.c':'harness','am_cia.c':'CIA (am_cia.c)','am_cores.c':'cores'}
for o,c in offs.items():
    ch=info.get(o) or [('??','??:0')]
    f,n=fileline(ch[0][1]); name=ch[0][0]
    if f=='am_chipset.c':
        if 7660<=n<=7700 or name=='am_cia_e_tick': k='CIA (E-tick block in am_chipset_tick)'
        elif name in('aud_tick',) or name.startswith('aud_'): k='audio DMA/channels (aud_*)'
        elif name.startswith('bpl_'): k='bitplane DMA (bpl_*)'
        elif name.startswith('cop_'): k='Copper (cop_*)'
        elif name.startswith('spr_'): k='sprite DMA (spr_*)'
        elif name.startswith('blt_'): k='Blitter (blt_*)'
        elif name.startswith('dsk_'): k='disk DMA (dsk_*)'
        elif name.startswith('ser_'): k='serial (ser_*)'
        elif name=='am_chipset_tick': k='chipset tick glue (pot, irq checks, derive)'; chip_lines[n]+=c
        elif name=='am_chipset_slot_class': k='slot classification'
        else: k='other chipset ('+name+')'
    else:
        k=BUS_FILES.get(f,'other:'+f)
        if f=='am_cia.c' and name=='am_cia_e_tick': k='CIA (am_cia.c)'
    cat[k]+=c; fn[(f,name)]+=c
tot=len(pcs)
print('samples',tot)
for k,v in cat.most_common(): print('%6.2f%%  %s'%(100.0*v/tot,k))
json.dump({'tot':tot,'cat':cat,'fn':[(a,b,c) for (a,b),c in fn.most_common(80)],'glue_lines':chip_lines.most_common(30)},open(sf+'.cats.json','w'))
