import glob,sys
def load(prefix):
    d={}
    for f in glob.glob(prefix+'.w*.txt'):
        L=open(f).read().split('\n'); h=L[0].split(); a,b=map(int,h[3].split('-'))
        kv={k:int(v) for k,v in (l.split() for l in L[1:] if l)}
        d[b//50]=kv
    return d
def agg(d,ts):
    out={}
    for t in ts:
        for k,v in d[t].items(): out[k]=out.get(k,0)+v
    return out
D=sys.argv[1]
S=load(D+'/spooky'); C=load(D+'/capri')
groups=[('spooky t65-95',S,range(70,100,5)),('spooky t305-345',S,range(305,350,5)),('spooky t355-365',S,range(355,370,5)),('spooky t265-280 (light)',S,range(265,285,5)),('spooky t285-295 (lightest)',S,range(285,300,5)),
        ('capri t185-200 (heavy)',C,range(185,205,5)),('capri t130-175 (light)',C,range(130,180,5))]
keys=None
rows=[]
for name,d,ts in groups:
    a=agg(d,ts); L=a['replays']
    r={'lines':L}
    for k,v in a.items():
        if k not in ('replays','replay_ticks'): r[k]=v/L
    rows.append((name,r))
ks=[k for k in rows[0][1] if k!='lines']
print('%-22s'%'per line'+''.join('%14s'%n.split(' (')[0][:14] for n,_ in rows))
print('%-22s'%'(window)'+''.join('%14s'%(n.split(' ',1)[1][:14]) for n,_ in rows))
for k in ['lines']+ks:
    print('%-22s'%k+''.join(('%14.1f'%r[k]) if k!='lines' else '%14d'%r[k] for _,r in rows))
