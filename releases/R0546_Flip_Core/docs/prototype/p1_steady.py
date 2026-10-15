#!/usr/bin/env python3
# P1b (non-normative): a time-driven steady-state model of the cut/publish/take protocol. One publication per period at phase u after the
# vertical blank; core 2 takes at the target (phase 0 of each period) and the request is applied rt microseconds later; the old buffer is
# released at the reply (hold 0) or one period after the issue (hold 1). Counts, over 2000 periods, the fields core 0 could not publish
# (fdrop: no free buffer at the cut) and the vblanks with nothing new (frep). Periods are 20000 us; the phase u and rt are swept.
import sys
P=20000
def sim(N, hold, u, rt, periods=2000, jitter=0):
    # events are processed in time order: pub at u + k*P, target at k*P, apply/reply at k*P+rt, hold expiry at k*P+P*hold
    S=0; busy={0}; held=[]; reserved=set(); d=1; closing=None; pub=[]  # pub: list of (buf) unconsumed
    ev=[]
    for k in range(periods):
        ev.append((k*P+u,1,'cut'))
        ev.append((k*P,0,'target'))
    ev.sort()
    fdrop=frep=fl=0; inflight=None; reply=[]
    import heapq
    h=[(t,pri,e,None) for (t,pri,e) in ev]; heapq.heapify(h)
    held=[] # (buf, until)
    while h:
        t,pri,e,arg=heapq.heappop(h)
        if e=='cut':
            res=set(busy)|{d}|set(pub)
            free=[b for b in range(N) if b not in res]
            if free:
                pub_new=d; d=free[0]; pub.append(pub_new)      # newest wins: older unconsumed ones become free when a newer one is taken
            else: fdrop+=1
        elif e=='target':
            for (b,u2) in list(held):
                if u2<=t: held.remove((b,u2)); busy.discard(b)
            if pub:
                new=pub[-1]; fdrop+=len(pub)-1; pub.clear(); busy.add(new); fl+=1
                heapq.heappush(h,(t+rt,0,'reply',new))
            else: frep+=1
        elif e=='reply':
            old=S; S=arg
            if hold==0: busy.discard(old)
            else: held.append((old,t-rt+P))
    return fdrop,frep,fl
if __name__=="__main__":
    print("fdrop+frep per 2000 periods; rows: publication phase u (us after the blank); cols: reply latency rt")
    for N,hold in ((3,0),(4,0),(3,1),(4,1)):
        print("N=%d hold=%d" % (N,hold))
        print("   u\\rt " + " ".join("%6d"%rt for rt in (200,500,1000,2000,4000)))
        for u in (0,100,300,500,1000,2000,5000,10000,19000):
            row=[]
            for rt in (200,500,1000,2000,4000):
                a,b,c=sim(N,hold,u,rt); row.append("%d/%d"%(a,b))
            print("  %6d " % u + " ".join("%6s"%x for x in row))
