"""R0551 Gate 1: 400 random cases, the scratch C instrument against dlmodel.py (the specification's executable form)."""
import subprocess,sys,random,os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import dlmodel
random.seed(551)
env=dict(os.environ,DL_PHI='6',DL_PHIH='6',DL_HMASK='1')
bad=0;n=0
for it in range(400):
    hires=random.randint(0,1); bpu=random.choice([1,2]); init1=random.randint(0,255)
    evs=[]; h=40
    for k in range(random.randint(2,8)):
        h+=random.choice([1,2,3,4,8])
        if h>200: break
        if random.random()<0.55: evs.append((h,'W',random.randint(0,65535),random.randint(0,65535)))
        else: evs.append((h,'C',random.randint(0,255)))
    args=['./scen',str(hires),str(bpu),'%x'%init1]
    for e in evs: args.append('%d:W:%x:%x'%(e[0],e[2],e[3]) if e[1]=='W' else '%d:C:%x'%(e[0],e[2]))
    c=subprocess.check_output(args,env=env).decode().strip()
    p=dlmodel.run(hires,init1,evs)
    if bpu==1: p=''.join('%x'%(int(x,16)&1) for x in p)
    c1=c if bpu==2 else ''.join('%x'%(int(x,16)&1) for x in c)
    n+=1
    if c1!=p: bad+=1
print('cases',n,'diffs',bad)
