#!/usr/bin/env python3
"""R0558 Gate 0: from the host line profile (lp.txt, R0555's lineprof.patch on the current tree; serial, host ns), the per-field
core-0 cost c_f (a field's wall time minus Denise's replay time) and Denise's d_f, in ns per line, and the per-window summary.
usage: lp_fields.py lp.txt out_fields.csv"""
import sys
rows=[]
for ln in open(sys.argv[1]):
    p=ln.split(); rows.append((int(p[0]),int(p[1]),int(p[2]),int(p[3]),int(p[4]),int(p[5])))
rows.sort()
fields=[]; cur_c=0; cur_d=0; n=0; started=False
for i in range(1,len(rows)):
    s,t,cd,d,vp,eof=rows[i]; ps,pt,pcd=rows[i-1][0],rows[i-1][1],rows[i-1][2]
    if s!=ps+1: continue
    c=(t-pt)-(cd-pcd)
    if started: cur_c+=c; cur_d+=d; n+=1
    if eof:
        if started and n: fields.append((cur_c/n,cur_d/n,n))
        cur_c=cur_d=0; n=0; started=True
with open(sys.argv[2],'w') as f:
    f.write('field,c_ns_per_line,d_ns_per_line,lines\n')
    for i,(c,d,n) in enumerate(fields): f.write('%d,%.1f,%.1f,%d\n'%(i+1,c,d,n))
print(len(fields),'fields')
