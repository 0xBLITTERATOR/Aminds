exec(open(__import__('os').path.join(__import__('os').path.dirname(__file__),'gate2_attempt3_reviewer_slot_sim.py')).read().split('best=[]')[0])
# Revision-5 mechanism: the virtual 68000 replays the previous line's internal-gap
# sequence closed-loop through the monitor, no count limit; when the sequence is
# exhausted it continues at the cap (gap 0). Steady state: gaps = the real CPU's.
def ref_gaps(o,g,lines=6):
    # steady-state Reference: list of gaps = [g]*n, n = accesses per line
    return [g]*run(o,g,lines)[1]
def replay_seq(o,seq):
    count=0;flag=0;nxt=0;pos=[];i=0
    for c in range(227):
        if flag: count=min(3,count+1)
        else: count=0
        flag=0;rel=False
        if o[c] and count>=3: count=0;rel=True
        if c>=nxt:
            if o[c] and rel:
                pos.append(c); g = seq[i] if i<len(seq) else 0; i+=1; nxt=c+2+g
            else: flag=1
    return pos
def realcpu(P,g):
    n=0;nxt=0
    for c in P:
        if c>=nxt: n+=1;nxt=c+2+g
    return n
worst_fast=[];worst_slow=[];blt_fast=[];blt_slow=[];steady_err=0
for planes in range(0,7):
  for spr in (True,False):
    o=table(planes,spr); nopen=sum(o)
    for ga in range(0,40):
      seq=ref_gaps(o,ga); P=replay_seq(o,seq)
      for gr in range(0,40):
        nref=run(o,gr)[1]; relref=run(o,gr)[0]
        nnew=realcpu(P,gr)
        if ga==gr and nnew!=nref: steady_err+=1
        e=(nnew-nref)/nref if nref else 0
        worst_fast.append((e,planes,spr,ga,gr,nref,nnew)); worst_slow.append((e,planes,spr,ga,gr,nref,nnew))
        # blitter words: open slots minus released
        wref=nopen-relref; wnew=nopen-len(P)
        b=(wnew-wref)/wref
        blt_fast.append((b,planes,spr,ga,gr,wref,wnew)); blt_slow.append((b,planes,spr,ga,gr,wref,wnew))
worst_fast.sort(reverse=True); worst_slow.sort(); blt_fast.sort(reverse=True); blt_slow.sort()
print("steady-state mismatches:",steady_err)
print("CPU faster worst:",worst_fast[:3]); print("CPU slower worst:",worst_slow[:3])
print("Blitter faster worst:",blt_fast[:3]); print("Blitter slower worst:",blt_slow[:3])
# lock-in check: start from an empty previous line (no accesses), real dense CPU
o=table(4,True); seq=[]
hist=[]
for L in range(6):
    P=replay_seq(o,seq); n=realcpu(P,0); hist.append(n); seq=[0]*n
print("from empty history, dense real CPU per line:",hist,"Reference:",run(o,0)[1])
# a line with ONE access then nothing (sparse previous line), real dense
seq=[200]; P=replay_seq(o,seq); print("prev line = one access then 200-gap; dense real gets",realcpu(P,0),"vs",run(o,0)[1])
