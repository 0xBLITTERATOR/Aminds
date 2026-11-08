# Per-path shares of Denise's REPLAY (core 1's work) from the PC samples; record-side functions (core 0) reported apart.
import sys,subprocess,collections,os
BIN=sys.argv[1]; files=sys.argv[2:]
PATH={'den_sprites':'sprites','den_collide':'collision','den_shift_cck':'serializers (planar->index)',
 'den_colour':'colour (palette/DPF/EHB/HAM)','den_cpath':'colour (palette/DPF/EHB/HAM)',
 'den_emit':'emit','den_emit_run':'emit','den_quiet_run':'emit',
 'den_tick':'tick glue (period loop, window compare, flags)','den_window':'tick glue (period loop, window compare, flags)',
 'den_replay_range':'replay loop, entries, row','den_apply_entry':'replay loop, entries, row','den_load_words':'replay loop, entries, row',
 'den_fold':'replay loop, entries, row','am_denise_replay_body':'replay loop, entries, row','am_denise_replay':'replay loop, entries, row',
 'den_collide_rebuild':'replay loop, entries, row','am_denise_reset':'replay loop, entries, row','am_denise_process_reset_only':'replay loop, entries, row'}
data={}; pcs=set()
for f in files:
    d={int(a,16):int(n) for a,n in (l.split() for l in open(f))}; data[f]=d; pcs|=set(d)
pcs=sorted(pcs)
out=subprocess.run(['addr2line','-a','-f','-i','-e',BIN]+['%x'%p for p in pcs],capture_output=True,text=True).stdout.split('\n')
chain={}; i=0; cur=None
while i<len(out):
    l=out[i]
    if l.startswith('0x'): cur=int(l,16); chain[cur]=[]; i+=1; continue
    if not l: i+=1; continue
    chain[cur].append((l,out[i+1] if i+1<len(out) else '')); i+=2
order=['sprites','collision','serializers (planar->index)','tick glue (period loop, window compare, flags)','emit','colour (palette/DPF/EHB/HAM)','replay loop, entries, row']
res={}
for f in files:
    tot=sum(data[f].values()); rep=collections.Counter(); rec=0; outside=0
    for p,n in data[f].items():
        c=chain.get(p,[])
        if not c or c[0][0]=='??': outside+=n; continue
        den=[fn for fn,loc in c if 'am_denise.c' in loc]
        if not den: continue
        if den[0] in PATH: rep[PATH[den[0]]]+=n
        else: rec+=n
    R=sum(rep.values())
    res[f]=(tot,R,rec,outside,rep)
names=[os.path.basename(f).replace('.pcs','') for f in files]
print('%-48s'%'path (share of the replay)'+''.join('%13s'%n for n in names))
for k in order: print('%-48s'%k+''.join('%12.1f%%'%(100*res[f][4][k]/res[f][1]) for f in files))
print('%-48s'%'replay samples / all samples'+''.join('%12.1f%%'%(100*res[f][1]/res[f][0]) for f in files))
print('%-48s'%'record side (core 0: record, digest) / all'+''.join('%12.1f%%'%(100*res[f][2]/res[f][0]) for f in files))
print('%-48s'%'outside the binary (libc: memcpy etc.) / all'+''.join('%12.1f%%'%(100*res[f][3]/res[f][0]) for f in files))
print('%-48s'%'samples'+''.join('%13d'%res[f][0] for f in files))
