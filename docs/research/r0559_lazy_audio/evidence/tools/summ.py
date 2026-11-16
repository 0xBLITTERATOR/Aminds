import sys,collections
d=collections.defaultdict(list); dig={}
for l in open(sys.argv[1]):
    t,b,i,ms,h=l.split(); d[(t,b)].append(float(ms)); dig[(t,b)]=h
titles=[]; builds=[]
for (t,b) in d:
    if t not in titles: titles.append(t)
    if b not in builds: builds.append(b)
base=builds[0]
for t in titles:
    bm=sum(d[(t,base)])/len(d[(t,base)])
    for b in builds:
        v=d[(t,b)]; m=sum(v)/len(v); sd=(sum((x-m)**2 for x in v)/len(v))**.5
        print("%-18s %-8s n=%d mean %.4f sd %.3f%% (%+.1f%% vs %s) digest %s %s"%(t,b,len(v),m,100*sd/m,100*(m-bm)/bm,base,dig[(t,b)],"" if dig[(t,b)]==dig[(t,base)] else "DIFF"))
