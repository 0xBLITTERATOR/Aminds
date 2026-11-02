"""R0551 Gate 1 revision: the case list (R3 plus the cases the blind review asked for), the scratch C instrument against dlmodel.py, and the mutant table.
usage: mutrun2.py [cases|mutants|sweep]"""
import subprocess,sys,os,random
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import dlmodel
from ivals import ivals
# name, hires, bpu, init1, events, two_lines
cases=[
 ('T-CONST d0',0,1,0,['40:W:ffff'],0),
 ('T-CONST d5',0,1,5,['40:W:ffff'],0),
 ('T-CONST d12',0,1,12,['40:W:ffff','48:W:f0f0'],0),
 ('T-CONST d15',0,1,15,['40:W:ffff','48:W:f0f0','56:W:0f0f','64:W:ffff'],0),
 ('T-DASH',0,1,0,['40:W:ffff','44:C:f'],0),
 ('T-INC-BEFORE',0,1,0,['40:W:ffff','44:C:5','48:W:ffff','56:W:ffff'],0),
 ('T-INC-WINDOW',0,1,0,['40:W:ffff','48:W:ffff','49:C:5','56:W:ffff','64:W:ffff'],0),
 ('T-INC-AFTER',0,1,0,['40:W:ffff','48:W:ffff','51:C:5','56:W:ffff','64:W:ffff'],0),
 ('T-DEC-EARLY',0,1,5,['40:W:ffff','48:W:f0f0','49:C:0','56:W:0f0f','64:W:ffff'],0),
 ('T-DEC-MISS low',0,1,5,['40:W:ffff','48:W:f0f0','50:C:0','56:W:0f0f','64:W:ffff'],0),
 ('T-DEC-MISS high',0,1,5,['40:W:ffff','48:W:f0f0','52:C:0','56:W:0f0f','64:W:ffff'],0),
 ('T-DEC-LATE',0,1,5,['40:W:ffff','48:W:f0f0','53:C:0','56:W:0f0f','64:W:ffff'],0),
 ('T-DEC-LAST',0,1,5,['40:W:ffff','48:W:f0f0','51:C:0'],0),
 ('T-ODDEVEN',0,2,0,['40:W:ffff:ffff','44:C:30','48:W:ffff:ffff','56:W:ffff:ffff'],0),
 ('T-HIRES-INC',1,1,0,['40:W:ffff','42:C:5','44:W:ffff','48:W:ffff','52:W:ffff'],0),
 ('T-HIRES-MASK d8',1,1,8,['40:W:ffff'],0),
 ('T-HIRES-CONST d3',1,1,3,['40:W:ffff'],0),
 ('T-MIDWORD',0,1,0,['40:W:ffff','43:W:aaaa'],0),
 ('T-NOLOAD',0,1,0,['40:W:ffff','44:C:7'],0),
 ('T-OVERFLOW',0,1,15,['40:W:ffff','41:W:f0f0','42:W:0f0f','43:W:aaaa'],0),
 ('T-QUEUE-FOUR',0,1,5,['40:W:ffff','48:W:f0f0','51:C:0','56:W:0f0f','64:W:ffff','72:W:f0f0','80:W:0f0f'],0),
 # new at the Gate 1 revision
 ('T-LOST',0,1,5,['40:W:ffff','43:C:0','44:W:f0f0'],0),
 ('T-REMOVE',0,1,5,['40:W:ffff','43:C:0','44:W:0000','45:W:0000','46:W:0000'],0),
 ('T-HSW-UP d0',0,1,0,['40:W:aaaa','44:B:1'],0),
 ('T-HSW-UP d5',0,1,5,['40:W:aaaa','44:B:1'],0),
 ('T-HSW-DOWN d0',1,1,0,['40:W:aaaa','44:B:0'],0),
 ('T-STALE',0,1,15,['40:W:ffff','47:C:1','50:C:f','56:C:1'],0),
 ('T-STALE-EDGE',0,1,15,['40:W:ffff','43:C:1','50:C:f'],0),
 ('T-DROP-TWO',0,1,5,['40:W:ffff','41:W:f0f0','42:W:0f0f','43:C:0'],0),
 ('T-ACROSS-HPOS0',0,1,15,['222:W:ffff'],1),
 ('T-ACROSS-HPOS0 inc',0,1,0,['222:W:ffff','223:C:f'],1),
]
def expected(hires,init1,evs,two):
    ev=[]
    for s in evs:
        a=s.split(':'); h=int(a[0]); t=a[1]
        if t=='W': ev.append((h,'W',int(a[2],16),int(a[3],16) if len(a)>3 else 0))
        elif t=='C': ev.append((h,'C',int(a[2],16)))
        else: ev.append((h,'H',int(a[2])))
    ev.sort(key=lambda e:e[0])
    r=dlmodel.run(hires,init1,ev,nper=1816 if two else 908)
    return (r[:908]+'|'+r[908:]) if two else r
def run(env,hires,bpu,init1,evs,two,exe='./scen'):
    evs=sorted(evs,key=lambda s:int(s.split(':')[0]))
    e=dict(os.environ,**env)
    if two: e['SCEN_TWO']='1'
    return subprocess.check_output([exe,str(hires),str(bpu),'%x'%init1]+evs,env=e).decode().strip()
def cmp(c,p,bpu):
    f=(lambda x:''.join('%x'%(int(ch,16)&1) if ch!='|' else '|' for ch in x)) if bpu==1 else (lambda x:x)
    return f(c)==f(p)
base=dict(DL_PHI='6',DL_PHIH='6')
muts={'M0 control':{}, 'M1 offset 4 (not 6)':dict(DL_PHI='4',DL_PHIH='4'), 'M1b offset 0':dict(DL_PHI='0',DL_PHIH='0'),
 'M2 level compare':dict(DL_MUT='2'), 'M3 one pending word':dict(DL_MUT='3'),
 'M4 even planes use PF1H':dict(DL_MUT='4'), 'M5 hires bit 3 not masked':dict(DL_HMASK='0'),
 'M6 a missed word is dropped':dict(DL_MUT='6'), 'M8 fourth landing dropped, not oldest':dict(DL_MUT='8'),
 'M9 lores delay masked to 3 bits':dict(DL_MUT='9'),
 'M13 an older pending entry survives a younger load (draft 1 reading)':dict(DL_MUT='13'),
 'M11 the shift rate follows BPLCON0 6 periods late':dict(DL_MUT='11'),
 'M12 stale at 128, not 68':dict(DL_STALE='127'),
 'M12b stale cut at 67 (an entry may not load at age 68)':dict(DL_STALE='67'),
 'M14 a load drops older entries of BOTH parities':dict(DL_MUT='20'),
 'M14b a load drops only the NEXT-older entry':dict(DL_MUT='21')}
def show(c):
    return ' '.join(str(ivals(x)) for x in c.split('|'))
if __name__=='__main__':
    mode=sys.argv[1] if len(sys.argv)>1 else 'cases'
    exp={n:expected(h,i1,evs,two) for n,h,b,i1,evs,two in cases}
    if mode=='cases':
        for n,h,b,i1,evs,two in cases:
            c=run(base,h,b,i1,evs,two); cb=run({},h,b,i1,evs,two,exe='./scen_base')
            print('%-20s model==py %s | base==model %s | %s'%(n,cmp(c,exp[n],b),cmp(c,cb,b),(show(c) if b==1 else show(c))))
            if not cmp(c,cb,b): print('     base:',show(cb))
    elif mode=='mutants':
        for m,env in muts.items():
            killed=[]
            for n,h,b,i1,evs,two in cases:
                e=dict(base); e.update(env)
                if not cmp(run(e,h,b,i1,evs,two),exp[n],b): killed.append(n)
            print(m,'->',killed if killed else 'NOT KILLED')
