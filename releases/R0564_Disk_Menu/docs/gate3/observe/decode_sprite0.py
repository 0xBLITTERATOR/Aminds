import sys
# decode logged sprite 0 writes: pairs POS,CTL (non-zero) per field
pos=ctl=None; last=None; rows=[]
for l in open(sys.argv[1]):
    t=l.split()
    if t[0]!='W' or t[3] not in('SPR0POS','SPR0CTL'): continue
    f=int(t[1]); v=int(t[4],16)
    if t[3]=='SPR0POS': pos=v
    else:
        if pos is not None and v!=0 and pos!=0:
            hs=(pos&0xFF)*2+(v&1); vs=(pos>>8)|(((v>>2)&1)<<8); ve=(v>>8)|(((v>>1)&1)<<8)
            r=(hs,vs,ve)
            if r!=last: rows.append((f,pos,v)+r); last=r
lo=int(sys.argv[2]); hi=int(sys.argv[3]); p=None
for r in rows:
    if lo<=r[0]<=hi:
        d='' if p is None else 'dH=%+d dV=%+d'%(r[3]-p[3],r[4]-p[4])
        print('field %d POS=%04X CTL=%04X hstart=%d vstart=%d vstop=%d %s'%(r+(d,))); 
    p=r
