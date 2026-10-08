import re,sys
def load(f):
    txt=open(f,'rb').read().decode('latin1')
    d={}
    for l in re.split(r'[\r\n]+',txt):
        if 'KS] t=' not in l: continue
        g=lambda k: int(re.search(r'\b'+k+r'=(-?\d+)',l).group(1))
        t=g('t'); 
        if t in d: continue
        rec=dict(t=t,ratio=g('ratio'),frame=g('frame'),step=g('max_step_cck'),late=g('late'),fields=int(re.search(r'fields=(\d+)',l).group(1)),thr=re.search(r'throttled=(\S+)',l).group(1))
        if ' pmu:' in l:
            for k in ['inst','cyc','brmis','brpred','ipc_x100']: rec[k]=int(re.search(r' pmu:.*?\b'+k+r'=(\d+)',l).group(1))
        d[t]=rec
    return d
S={k:load(f'logs/r0532_{k}.log') for k in ['S1','S2','S4']}
C,K,R=S['S1'],S['S2'],S['S4']
ss=list(range(65,125,5))
def mean(d,k): return sum(d[t][k] for t in ss)/len(ss)
for name,d in [('C',C),('K',K),('R',R)]:
    print(name,'ratio',[d[t]['ratio'] for t in ss],'mean %.2f'%mean(d,'ratio'),'inst %.4e cyc %.4e brmis %.4e ipc %.3f'%(mean(d,'inst'),mean(d,'cyc'),mean(d,'brmis'),mean(d,'inst')/mean(d,'cyc')))
    print('  steps equal C?', all(d[t]['step']==C[t]['step'] for t in ss), 'late=fields', all(d[t]['late']==d[t]['fields'] for t in ss), 'thr', set(d[t]['thr'] for t in ss))
F=sum(C[t]['frame']-C[t-5]['frame'] for t in ss)/len(ss)
dIs=6729448*F
def rule(C,K,label):
    RC=mean(C,'ratio'); YC=mean(C,'cyc'); YK=mean(K,'cyc'); IPC=mean(C,'inst')/YC
    g=mean(K,'ratio')-RC
    pts=lambda S: RC*S/(YC-S)
    gcyc=pts(YC-YK)
    dI=mean(C,'inst')-mean(K,'inst'); r=dI-dIs; M=mean(K,'brmis')-mean(C,'brmis')
    tau=0.5*YC/RC
    gf=pts(dIs/3); gc=pts(dIs/IPC)
    Mm=max(-M,0); Mp=max(M,0); rp=max(r,0); rm=max(-r,0)
    G=lambda k: YK+k*Mm+rp/3-(YC-dIs/3)
    Gc20=YK+20*Mm+rp/IPC-(YC-dIs/3)
    Z=(YC-dIs/IPC)-YK; Zs=Z+rm/3; Eu10=10*Mm+rp/3; Eu20=20*Mm+rp/3
    print(f'\n{label}: F={F:.2f} dI_s={dIs:.4e} RC={RC:.2f} g(ratio)={g:.2f} g(cyc)={gcyc:.2f} IPC_C={IPC:.3f}')
    print(f'  floor g_f={gf:.2f} centre g_c={gc:.2f} band [{gf-0.5:.2f},{gc+0.5:.2f}]')
    print(f'  dI={dI:.4e} r={r:.4e} (P1 |r|<=0.7e9: {abs(r)<=0.7e9}) M={M:.4e}')
    print(f'  tau_cyc={tau:.4e} G(10)={G(10):.4e} G(20)={G(20):.4e} Gc(20)={Gc20:.4e}')
    print(f'  surplus Z={Z:.4e} Z*={Zs:.4e} Eu10={Eu10:.4e} Eu20={Eu20:.4e}')
rule(C,K,'K vs C')
rule(R,K,'K vs R (info)')
# deficits
for name,d in [('C',C),('K',K),('R',R)]:
    deficit=0; out=[]
    for t in sorted(d):
        if t>125: break
        deficit+=5*(1-d[t]['ratio']/100); 
        if t in (60,120): out.append((t,round(deficit,2)))
    print(name,'deficit',out)
