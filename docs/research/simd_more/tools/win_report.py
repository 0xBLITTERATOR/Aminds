# usage: win_report.py spooky_windows.txt -> per ~5 s window (78,000 lines) differences of the cumulative counters; columns: t, sprite calls %ticked periods, idle %, present periods %, active %clocks, pend+load %active, HAM%, DUAL%
import sys
names="tick active plain pend load pfquiet win4 lines present_periods periods qrun_cck hires bpusum ehb ham dual e_landing e_bplcon0 e_bplcon1 e_bplcon2 e_color e_spr e_diw e_clxcon e_bpl1dat e_reset e_other breakers spr_nonquiet_tick spr_calls spr_idle spr_live".split()
prev=None; rows=[]
for l in open(sys.argv[1]):
    f=l.split(); w=int(f[0][1:]); v=[int(x) for x in f[1:1+len(names)]]
    d=dict(zip(names,v)); 
    if prev: d={k:d[k]-prev[k] for k in d}; 
    prev=dict(zip(names,v)); rows.append((w,d))
print('t   spr_calls%ticks idle%  present%per  active%clk  live_ch/call  breakers/line  ham%act dual%act')
for w,d in rows:
    t=5*w; ccks=d['tick']+d['qrun_cck']
    sc=d['spr_calls']; 
    print('%3d  %5.1f  %5.1f  %5.1f  %5.1f  %5.2f  %6.3f  %5.1f %5.1f'%(t,100*sc/max(4*d['tick'],1),100*d['spr_idle']/max(sc,1),100*d['present_periods']/max(d['periods'],1),100*d['active']/max(ccks,1),d['spr_live']/max(sc,1),d['breakers']/max(d['lines'],1),100*d['ham']/max(d['active'],1),100*d['dual']/max(d['active'],1)))
# near-edge windows of R0583 (board D_1 >= 88,000): t = 35,40,145-165,190,195,300-345
edge=[35,40,145,150,155,160,165,190,195,300,305,310,315,320,325,330,335,340,345]
S=dict(sc=0,idle=0,tick=0,pres=0,per=0)
for w,d in rows:
    if 5*w in edge: S['sc']+=d['spr_calls']; S['idle']+=d['spr_idle']; S['tick']+=d['tick']; S['pres']+=d['present_periods']; S['per']+=d['periods']
print('NEAR-EDGE windows (19, windows approximate: 78,000 lines each): sprite calls %.1f%% of ticked periods, idle %.1f%% of calls, periods with sprite present %.1f%%'%(100*S['sc']/(4*S['tick']),100*S['idle']/S['sc'],100*S['pres']/S['per']))
