import subprocess,sys,os
sys.path.insert(0,'.')
import dlmodel
cases=[
 ('T-CONST d0',0,1,0,['40:W:ffff']),
 ('T-CONST d5',0,1,5,['40:W:ffff']),
 ('T-CONST d12 lores',0,1,12,['40:W:ffff','48:W:f0f0']),
 ('T-CONST d15 lores',0,1,15,['40:W:ffff','48:W:f0f0','56:W:0f0f','64:W:ffff']),
 ('T-DASH 0->15 after load',0,1,0,['40:W:ffff','44:C:f']),
 ('T-INC-BEFORE',0,1,0,['40:W:ffff','44:C:5','48:W:ffff','56:W:ffff']),
 ('T-INC-WINDOW',0,1,0,['40:W:ffff','48:W:ffff','49:C:5','56:W:ffff','64:W:ffff']),
 ('T-INC-AFTER',0,1,0,['40:W:ffff','48:W:ffff','51:C:5','56:W:ffff','64:W:ffff']),
 ('T-DEC-EARLY C=0@49',0,1,5,['40:W:ffff','48:W:f0f0','49:C:0','56:W:0f0f','64:W:ffff']),
 ('T-DEC-MISS C=0@50',0,1,5,['40:W:ffff','48:W:f0f0','50:C:0','56:W:0f0f','64:W:ffff']),
 ('T-DEC-MISS C=0@52',0,1,5,['40:W:ffff','48:W:f0f0','52:C:0','56:W:0f0f','64:W:ffff']),
 ('T-DEC-LATE C=0@53',0,1,5,['40:W:ffff','48:W:f0f0','53:C:0','56:W:0f0f','64:W:ffff']),
 ('T-DEC-LAST (no next word)',0,1,5,['40:W:ffff','48:W:f0f0','51:C:0']),
 ('T-ODDEVEN',0,2,0,['40:W:ffff:ffff','44:C:30','48:W:ffff:ffff','56:W:ffff:ffff']),
 ('T-HIRES-INC',1,1,0,['40:W:ffff','42:C:5','44:W:ffff','48:W:ffff','52:W:ffff']),
 ('T-HIRES-MASK d8',1,1,8,['40:W:ffff']),
 ('T-HIRES-CONST d3',1,1,3,['40:W:ffff']),
 ('T-MIDWORD',0,1,0,['40:W:ffff','43:W:aaaa']),
 ('T-OVERFLOW 4 landings in 4 clocks, d=15',0,1,15,['40:W:ffff','41:W:f0f0','42:W:0f0f','43:W:aaaa']),
 ('T-QUEUE-FOUR (miss then 4 landings)',0,1,5,['40:W:ffff','48:W:f0f0','51:C:0','56:W:0f0f','64:W:ffff','72:W:f0f0','80:W:0f0f']),
]
def expected(hires,init1,evs):
    ev=[]
    for s in evs:
        a=s.split(':'); h=int(a[0]); t=a[1]
        ev.append((h,'W',int(a[2],16),int(a[3],16) if len(a)>3 else 0) if t=='W' else (h,'C',int(a[2],16)))
    ev.sort(key=lambda e:e[0])
    return dlmodel.run(hires,init1,ev)
def run(env,hires,bpu,init1,evs):
    evs=sorted(evs,key=lambda s:int(s.split(':')[0]))
    e=dict(os.environ,**env)
    return subprocess.check_output(['./scen',str(hires),str(bpu),'%x'%init1]+evs,env=e).decode().strip()
def cmp(c,p,bpu):
    if bpu==1: c=''.join('%x'%(int(x,16)&1) for x in c); p=''.join('%x'%(int(x,16)&1) for x in p)
    return c==p
base=dict(DL_PHI='6',DL_PHIH='6')
muts={'M0 control':{}, 'M1 offset 4 (not 6)':dict(DL_PHI='4',DL_PHIH='4'), 'M1b offset 0':dict(DL_PHI='0',DL_PHIH='0'),
 'M2 level compare (no wait for the next word)':dict(DL_MUT='2'), 'M3 one pending word':dict(DL_MUT='3'),
 'M4 even planes use PF1H':dict(DL_MUT='4'), 'M5 hires bit 3 not masked':dict(DL_HMASK='0'),
 'M6 a missed word is dropped':dict(DL_MUT='6'), 'M8 the fourth landing is dropped, not the oldest':dict(DL_MUT='8'),
 'M9 lores delay masked to 3 bits':dict(DL_MUT='9')}
exp={}
for name,hires,bpu,init1,evs in cases: exp[name]=expected(hires,init1,evs)
for m,env in muts.items():
    killed=[]
    for name,hires,bpu,init1,evs in cases:
        e=dict(base); e.update(env)
        if not cmp(run(e,hires,bpu,init1,evs),exp[name],bpu): killed.append(name)
    print(m,'->',killed if killed else 'NOT KILLED')
