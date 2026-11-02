"""T-SWEEP (Gate 1 revision): seeded random cases, the scratch C instrument against dlmodel.py. Two generators:
general (landings, BPLCON1 writes, BPLCON0 HIRES switches, spacing 1-8 colour clocks) and interleaved (two writers: landings 1-3 clocks apart and writes between them)."""
import subprocess,sys,random,os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import dlmodel
def gen(rng,mode):
    hires=rng.randint(0,1); bpu=rng.choice([1,2]); init1=rng.randint(0,255); evs=[]; h=40
    n=rng.randint(2,8) if mode=='general' else rng.randint(4,10)
    for k in range(n):
        if mode=='general': h+=rng.choice([1,2,3,4,8])
        else: h+=rng.choice([1,1,2,3])
        if h>200: break
        r=rng.random()
        if mode=='general':
            if r<0.45: evs.append((h,'W',rng.randint(0,65535),rng.randint(0,65535)))
            elif r<0.85: evs.append((h,'C',rng.randint(0,255)))
            else: evs.append((h,'H',rng.randint(0,1)))
        else:
            if r<0.6: evs.append((h,'W',rng.randint(0,65535),rng.randint(0,65535)))
            else: evs.append((h,'C',rng.randint(0,255)))
    return hires,bpu,init1,evs
def main(mode,seed,n,env_extra={}):
    rng=random.Random(seed); bad=0
    env=dict(os.environ,DL_PHI='6',DL_PHIH='6',DL_HMASK='1',**env_extra)
    for it in range(n):
        hires,bpu,init1,evs=gen(rng,mode)
        args=['./scen',str(hires),str(bpu),'%x'%init1]
        for e in evs:
            args.append('%d:W:%x:%x'%(e[0],e[2],e[3]) if e[1]=='W' else ('%d:C:%x'%(e[0],e[2]) if e[1]=='C' else '%d:B:%d'%(e[0],e[2])))
        c=subprocess.check_output(args,env=env).decode().strip()
        p=dlmodel.run(hires,init1,evs)
        f=(lambda x:''.join('%x'%(int(ch,16)&1) for ch in x)) if bpu==1 else (lambda x:x)
        if f(c)!=f(p): bad+=1
    print(mode,'seed',seed,'cases',n,'diffs',bad)
if __name__=='__main__':
    main(sys.argv[1],int(sys.argv[2]),int(sys.argv[3]))
