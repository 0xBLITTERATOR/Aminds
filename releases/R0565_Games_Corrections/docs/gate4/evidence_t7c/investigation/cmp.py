import re,sys
def load(p):
    D={}
    for l in open(p):
        if l.startswith('F '):
            kv=dict(re.findall(r'(\w+)=(\S+)',l)); D[int(l.split()[1])]=kv
    return D
b=load('wc-base.out'); a=load('wc-new.out')
def I(r,k): return int(r[k])
def summ(name,D,lo,hi):
    fs=range(lo,hi+1)
    ks=['steps','stop','ins','cck','stopcck','bltcck','per1cck']
    t={k:sum(I(D[f],k) for f in fs) for k in ks}
    p1=[f for f in fs if D[f]['per']=='1,1,1,1']
    print('%-5s %d-%d: '%(name,lo,hi)+' '.join('%s=%d'%(k,t[k]) for k in ks), 'p1fields=%d (%s..%s)'%(len(p1),p1[:1],p1[-1:]))
for lo,hi in [(1,104),(105,249),(250,499),(250,500),(314,392),(500,749)]:
    summ('base',b,lo,hi); summ('new',a,lo,hi)
