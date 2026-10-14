import json,sys
titles=['capricorn_one','state_of_the_art','workbench_13']; tag=sys.argv[1] if len(sys.argv)>1 else 'lean'
res={}
for t in titles:
    d=json.load(open('w/%s.%s.samples.cats.json'%(tag,t))); cat=d['cat']; tot=d['tot']
    den=cat.get('Denise',0)+cat.get('other:am_denise.h',0); pa=cat.get('Paula output',0); hn=cat.get('harness',0)
    bus=tot-den-pa-hn
    res[t]=(tot,den,pa,hn,bus,cat)
    print('== %s: total %d samples; Denise %.1f%%, Paula out %.1f%%, harness %.1f%%, BUS PROCESS %.1f%% of run'%(t,tot,100*den/tot,100*pa/tot,100*hn/tot,100*bus/tot))
names=sorted({k for r in res.values() for k in r[5]},key=lambda k:-sum(r[5].get(k,0)/r[4] for r in res.values()))
print('%-52s %10s %10s %10s'%('share of the BUS PROCESS (%)','Capricorn','SotA','Workbench'))
for k in names:
    if k in('Denise','other:am_denise.h','Paula output','harness'): continue
    v=[100*r[5].get(k,0)/r[4] for r in res.values()]
    if max(v)>=0.15: print('%-52s %10.2f %10.2f %10.2f'%(k,*v))
