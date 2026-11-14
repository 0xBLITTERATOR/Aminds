#!/usr/bin/env python3
"""R0558 Gate 0: host-to-board relation, anchored on the all-P K capture. usage: calib.py fields.csv ck_table_kallp.txt"""
import sys,csv,statistics as st
F=[(float(r['c_ns_per_line']),float(r['d_ns_per_line'])) for r in csv.DictReader(open(sys.argv[1]))]
board={}
for l in open(sys.argv[2]).read().split('\n')[1:]:
    p=l.split()
    if len(p)>=14: board[int(p[0])]=dict(T=float(p[1]),tmed=float(p[7]),tp95=float(p[8]),tmax=float(p[9]),D1=float(p[13]))
print("  t  host_c  host_d | board_D1  D1/d | board_T   T/c(if limit) | host c: max  p95")
out={}
for t in sorted(board):
    w=F[(t-5)*50:t*50]
    if not w: continue
    c=st.mean(x[0] for x in w); d=st.mean(x[1] for x in w)
    cs=sorted(x[0] for x in w); b=board[t]
    out[t]=(c,d)
    print("%3d %7.0f %7.0f | %7.0f %6.2f | %7.0f %6.2f | %7.0f %7.0f"%(t,c,d,b['D1'],b['D1']/d if d else 0,b['T'],b['T']/c,cs[-1],cs[int(.95*len(cs))]))
