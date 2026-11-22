import re,sys,statistics as st
def load(p):
    W={}
    for l in open(p,errors='replace'):
        m=re.search(r'\] t=(\d+)s frame=(\d+).*?inst=(\d+).*?brmis=(\d+).*?l1d=(\d+).*?aw: fields=(\d+) fill_min=(\d+) rs_step=(\d+)\.\.(\d+) lead_min_us=(-?\d+) late=(\d+)',l)
        if m and int(m.group(1)) not in W: W[int(m.group(1))]=dict(frame=int(m.group(2)),inst=int(m.group(3)),brmis=int(m.group(4)),l1d=int(m.group(5)),fields=int(m.group(6)),fill=int(m.group(7)),rs0=int(m.group(8)),lead=int(m.group(10)),late=int(m.group(11)), dm=(re.search(r"dm_opens=([1-9])",l) is not None))
    return W
x=load(sys.argv[1]); n=load(sys.argv[2])
d=[];rows=[]
for t in sorted(set(x)&set(n)):
    if n[t]['dm']: break
    a,b=x[t],n[t]
    rows.append((t,a['lead'],b['lead'],b['lead']-a['lead'],a['late'],b['late'],100.0*(b['inst']-a['inst'])/a['inst'],100.0*(b['brmis']-a['brmis'])/a['brmis'],100.0*(b['l1d']-a['l1d'])/a['l1d'],a['fill'],b['fill']))
    if a['late']==0 and b['late']==0: d.append(b['lead']-a['lead'])
print(' t   x1lead  r65lead   diff  x1late r65late  dinst%  dbrmis%  dl1d%  fill x1/r65')
for r in rows: print('%3d %8d %8d %7d %5d %5d %+7.2f %+7.2f %+7.2f %5d %5d'%r)
print('windows both slack:',len(d),'median diff (R0565 - x1) us',st.median(d),'mean',round(st.mean(d)),'min',min(d),'max',max(d), 'R0565 better in',sum(1 for v in d if v>0))
