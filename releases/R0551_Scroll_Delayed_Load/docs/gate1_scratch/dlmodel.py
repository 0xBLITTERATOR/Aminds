"""R0551 Gate 1: the delayed-load model, as an executable specification (two planes, one per parity). Not the code: the
specification's own formulation, used to derive the expected values of the new tests and to cross-check the scratch C instrument."""
import sys
PHI=6; DEPTH=3; STALE=128
def run(hires, init1, events, nper=908, hmask=True, phi=PHI):
    # events: list of (hpos, 'W', p1, p2) or (hpos, 'C', value); a write at hpos h lands after clock h's tick -> effective from clock h+1
    ev={}
    for e in events: ev.setdefault(e[0]+1,[]).append(e)
    bplcon1=init1
    q=[]            # entries: dict(w=[w1,w2], c=int, alive=[1,1]) oldest first
    sr=[0,0]; srl=[0,0]; out=[0,0]
    codes=[]
    W=16 if hires else 32
    for clock in range(nper//4):
        for e in ev.get(clock,[]):
            if e[1]=='C': bplcon1=e[2]
            else:
                if len(q)==DEPTH: q.pop(0)
                q.append(dict(w=[e[2], e[3] if len(e)>3 else 0], c=0, alive=[1,1]))
        d=[bplcon1&15,(bplcon1>>4)&15]
        if hires and hmask: d=[x&7 for x in d]
        for qq in range(4):
            for P in range(2):
                tgt=2*d[P]+phi
                for en in q:
                    if en['alive'][P] and en['c']>=tgt and (en['c']-tgt)%W==0:
                        sr[P]=en['w'][P]; srl[P]=16; en['alive'][P]=0
            if hires or qq%2==0:
                for P in range(2):
                    if srl[P]>0:
                        out[P]=(sr[P]>>15)&1; sr[P]=(sr[P]<<1)&0xFFFF; srl[P]-=1
                    else: out[P]=0
            codes.append(out[0]|(out[1]<<1))
            for en in q: en['c']+=1
            while q and ((not q[0]['alive'][0] and not q[0]['alive'][1]) or q[0]['c']>=STALE): q.pop(0)
    return ''.join('%x'%c for c in codes)
if __name__=='__main__':
    pass
