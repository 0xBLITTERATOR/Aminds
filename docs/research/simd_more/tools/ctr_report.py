# usage: ctr_report.py FILE.ctr [label]  -> derived coverage numbers from the SIMD-more counters
import sys
c={}; 
for l in open(sys.argv[1]):
    k,v=l.split(); c[k]=int(v)
lab=sys.argv[2] if len(sys.argv)>2 else sys.argv[1]
ccks=c['tick']+c['qrun_cck']
a=c['active']
print('== %s'%lab)
print(' clocks replayed %d (lines %d): in quiet runs %.1f%%, ticked %.1f%%'%(ccks,c['lines'],100*c['qrun_cck']/ccks,100*c['tick']/ccks))
print(' of ticked clocks: playfield-quiet %.1f%%, ACTIVE (serialisers live) %.1f%% of ticks = %.1f%% of all clocks'%(100*c['pfquiet']/c['tick'],100*a/c['tick'],100*a/ccks))
print(' of ACTIVE clocks: no word pending %.1f%%, word pending/no load this clock %.1f%%, a load this clock %.1f%%'%(100*c['plain']/a,100*c['pend']/a,100*c['load']/a))
print(' hires share of active %.1f%%; mean BPU %.2f; EHB clocks %.1f%%, HAM %.1f%%, DUAL %.1f%% (of ticked non-quiet clocks)'%(100*c['hires']/max(a,1),c['bpusum']/max(a,1),100*c['ehb']/max(a,1),100*c['ham']/max(a,1),100*c['dual']/max(a,1)))
print(' batch breakers (BPLCON0, BPLCON1, BPL1DAT, RESET entries): %d = %.3f per line; entries per line: landing %.2f colour %.3f sprite-reg %.3f bplcon2 %.4f'%(c['breakers'],c['breakers']/c['lines'],c['e_landing']/c['lines'],c['e_color']/c['lines'],c['e_spr']/c['lines'],c['e_bplcon2']/c['lines']))
tot=sum(v for k,v in c.items() if k.startswith('runhist_ge'))
print(' breaker-free active stretches, cck-weighted: '+', '.join('>=%d:%.1f%%'%(int(k[10:]),100*v/tot) for k,v in c.items() if k.startswith('runhist_ge') and v and 100*v/tot>=0.5))
print(' periods %d; periods with a sprite present %.1f%%; in-window periods %.1f%%'%(c['periods'],100*c['present_periods']/c['periods'],100*c['win4']/c['periods']))
sc=c['spr_calls']
if sc: print(' SPRITE PHASE full-path calls %d (%.1f%% of the %d ticked periods); IDLE calls (no live channel, no comparator match) %.1f%% of calls; mean live channels per call %.2f'%(sc,100*sc/(4*c['tick']),4*c['tick'],100*c['spr_idle_calls']/sc,c['spr_live_channel_sum']/sc))
