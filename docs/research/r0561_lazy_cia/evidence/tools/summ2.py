import sys,collections,statistics as st
d=collections.defaultdict(dict); dig={}
for l in open(sys.argv[1]):
    p=l.split()
    if len(p)!=5: continue
    t,b,i,ms,h=p; d[(t,b)][int(i)]=float(ms); dig[(t,b)]=h
titles=[];builds=[]
for (t,b) in d:
    if t not in titles: titles.append(t)
    if b not in builds: builds.append(b)
base=builds[0]
for t in titles:
    reps=sorted(d[(t,base)])
    for b in builds:
        v=[d[(t,b)][i] for i in sorted(d[(t,b)])]
        m=sum(v)/len(v); sd=(sum((x-m)**2 for x in v)/len(v))**.5
        pr=[100*(d[(t,b)][i]-d[(t,base)][i])/d[(t,base)][i] for i in reps if i in d[(t,b)]]
        bm=min(d[(t,base)].values())
        print("%-17s %-5s n=%d mean %.4f sd %.2f%% min %.4f (%+.1f%% min-vs-min) median %.4f | paired per rep: %s mean %+.1f%% range %+.1f..%+.1f | %s%s"%(t,b,len(v),m,100*sd/m,min(v),100*(min(v)-bm)/bm,st.median(v)," ".join("%+.1f"%x for x in pr),sum(pr)/len(pr),min(pr),max(pr),dig[(t,b)],"" if dig[(t,b)]==dig[(t,base)] else " DIFF"))
