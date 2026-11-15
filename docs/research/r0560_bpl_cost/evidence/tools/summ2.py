import sys,collections,statistics as st
d=collections.defaultdict(list); dig={}
for l in open(sys.argv[1]):
    t,b,i,ms,h=l.split(); d[(t,b)].append(float(ms)); dig[(t,b)]=h
titles=[];builds=[]
for (t,b) in d:
    if t not in titles: titles.append(t)
    if b not in builds: builds.append(b)
base=builds[0]
for t in titles:
    bm=st.mean(d[(t,base)]); bmin=min(d[(t,base)]); bmed=st.median(d[(t,base)])
    for b in builds:
        v=d[(t,b)]; m=st.mean(v); sd=st.pstdev(v)
        print("%-17s %-7s n=%d mean %.4f sd %.2f%% min %.4f med %.4f | vs %s: mean %+.1f%% min %+.1f%% med %+.1f%% | range %.4f-%.4f | digest %s%s"%(t,b,len(v),m,100*sd/m,min(v),st.median(v),base,100*(m-bm)/bm,100*(min(v)-bmin)/bmin,100*(st.median(v)-bmed)/bmed,min(v),max(v),dig[(t,b)],"" if dig[(t,b)]==dig[(t,base)] else " DIFF"))
