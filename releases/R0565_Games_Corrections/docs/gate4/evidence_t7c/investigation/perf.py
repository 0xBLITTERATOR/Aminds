import re
def load(p):
    D=[];c=0
    for l in open(p):
        if l.startswith('F '):
            kv=dict(re.findall(r'(\w+)=(\S+)',l)); f=int(l.split()[1]); cc=int(kv['cck']); D.append((f,c,cc,int(kv['steps']),int(kv['ins']),int(kv['stop']),int(kv['bltcck']),kv['per'],kv['pc'],kv['irq'],kv['dmacon'])); c+=cc
    return D
b=load('wc-base.out'); a=load('wc-new.out')
import bisect
bs=[r[1] for r in b]
print('new field: start_cck  ins  stop  | base field covering start: ins stop | per  dmacon')
for r in a:
    if 240<=r[0]<=400:
        i=bisect.bisect_right(bs,r[1])-1; q=b[i]
        print('%4d %10d %6d %6d %6d | b%4d %6d %6d | %s %s %s irq=%s / %s'%(r[0],r[1],r[4],r[5],r[3],q[0],q[4],q[5],r[7],q[7],r[10],r[9],q[9]))
