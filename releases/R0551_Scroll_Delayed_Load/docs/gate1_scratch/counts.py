"""R0551 Gate 1 revision, C1: the overscan1-6 / overscan1b-6b readings. For each test: the number of trigger lines (one per BPLCON1 step, k = 1..15, lores block)
on which the machine draws an anomaly (a lit or dark double: a repeated or a missing lores pixel) whose start is at or left of lores x 447 (the photographs'
visible edge), for today's code ('base'), the final model with the load offset 6 ('model'), 4, 0, and 'e2' (the model with the load 2 periods later than the
landing + 6: a hypothesis knob of the scratch instrument, NOT admitted by C-DN10); and the anomaly positions k = 1..15.
usage: counts.py  (reads out/<tag>_<test>/f001250.ppm written by run3.sh)"""
import sys,os
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from osc import ours_anoms
def seq(tag,t,lim=452):
    out=[]
    for j in range(15):
        try: a=ours_anoms(tag,t,0x39+6*j,umin=300,umax=lim)
        except Exception: a=[]
        out.append((a[-1][0]*(1 if a[-1][2]=='D' else -1)) if a else 0)
    return out
tags=[('base','base'),('m0','offset 0'),('m4','offset 4'),('model','offset 6 (final)'),('e2','offset 6 + 2 periods (hypothesis)')]
tests=['overscan%d'%i for i in range(1,7)]+['overscan%db'%i for i in range(1,7)]
print('count of trigger lines with an anomaly starting at lores x <= 447 (of 15)')
print('test        '+'  '.join('%-9s'%t for t,_ in tags))
for t in tests:
    row=[]
    for tag,_ in tags:
        s=seq(tag,t); row.append(sum(1 for v in s if v and abs(v)<=447))
    print('%-11s '%t+'  '.join('%-9d'%v for v in row))
print()
print('anomaly start per k = 1..15 (lores x; negative = a lit double, positive = a dark double, 0 = none)')
for t in tests:
    for tag,name in tags:
        print('%-11s %-34s %s'%(t,name,seq(tag,t)))
