exec(open(__import__('os').path.join(__import__('os').path.dirname(__file__),'gate2_attempt3_reviewer_slot_sim.py')).read().split('best=[]')[0])
# Reference run with continuous time, recording per line: gap sequence (as the
# CPU's own record: the gap after each access), the entry phase (clocks from
# line start to the first request, or 0 if a request is pending at line start)
def ref_lines(o,g,lines=10):
    count=0;flag=0;nxt=0;t=0;rec=[]
    for L in range(lines):
        gaps=[];n=0;phase=max(0,nxt-t);pend_in=(nxt<=t)
        for c in range(227):
            if flag: count=min(3,count+1)
            else: count=0
            flag=0;rel=False
            if o[c] and count>=3: count=0;rel=True
            if t>=nxt:
                if o[c] and rel: n+=1;gaps.append(g);nxt=t+2+g
                else: flag=1
            t+=1
        rec.append(dict(n=n,gaps=gaps,phase=phase,pend_out=(nxt<=t),count=count,flag=flag,next_in=max(0,nxt-t)))
    return rec
def replay(o,seq,phase,count0=0,flag0=0):
    count=count0;flag=flag0;nxt=phase;pos=[];i=0
    for c in range(227):
        if flag: count=min(3,count+1)
        else: count=0
        flag=0;rel=False
        if o[c] and count>=3: count=0;rel=True
        if c>=nxt:
            if o[c] and rel:
                pos.append(c); gg=seq[i] if i<len(seq) else 0; i+=1; nxt=c+2+gg
            else: flag=1
    return pos
def realcpu(P,g,phase):
    n=0;nxt=phase
    for c in P:
        if c>=nxt: n+=1;nxt=c+2+g
    return n
tot=0;bad=0;worst=0
for planes in range(0,7):
  for spr in (True,False):
    o=table(planes,spr)
    for g in range(0,40):
      rec=ref_lines(o,g,12)
      for L in range(2,12):
        prev=rec[L-1];cur=rec[L]
        # virtual: previous line's gap sequence, this line's entry state (published: monitor count/flag, time to next request)
        P=replay(o,prev['gaps'],cur['phase'],rec[L-1]['count'],rec[L-1]['flag'])
        n=realcpu(P,g,cur['phase']); tot+=1
        if n!=cur['n']: bad+=1; worst=max(worst,abs(n-cur['n']))
print("constant-gap demand, previous-line sequence + published entry state: lines",tot,"mismatch",bad,"worst |delta accesses|",worst)
