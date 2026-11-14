#!/usr/bin/env python3
"""R0558: instructions a line on core 0 against work and waits, R0553's K capture (waits counted: fq, ww, mw) -> inst/line = a*O_P + b*W by least squares
(no numpy: normal equations), then the same stretches on R0555's all-P capture (no waits, but the pacing spin is in the instructions where T_P = 95,999)."""
import re
P=re.compile(r"^\[CK\] (\d+) P n=(\d+) lines=(\d+) cyc=(\d+) ticks=(\d+) .*? ev=(\d+)/(\d+)/(\d+)/(\d+)/(\d+)/(\d+) fq=(\d+)/(\d+) ww=(\d+)/(\d+) mw=(\d+)/(\d+)")
def rd(path):
    out={}
    for l in open(path,'rb').read().replace(b'\0',b'').decode('latin1').split('\n'):
        m=P.match(l)
        if m:
            g=[int(x) for x in m.groups()]; t,n,ln,cyc,tk=g[:5]
            W=(g[12]+g[14]+g[16])*cyc/tk/ln
            out[t]=(cyc/ln,W,g[5]/ln)
    return out
a=rd('releases/R0553_Denise_Replay/tests/target/sitting_2026-11-08/r0553_k_spooky.log')
b=rd('releases/R0555_Spooky_Real_Time/tests/target/sitting_2026-11-14/r0555_kallp_spooky.log')
ts=[t for t in a if 25<=t<=380]
S11=S12=S22=R1=R2=0.0
for t in ts:
    o=a[t][0]-a[t][1]; w=a[t][1]; y=a[t][2]
    S11+=o*o; S12+=o*w; S22+=w*w; R1+=o*y; R2+=w*y
det=S11*S22-S12*S12; ca=(R1*S22-R2*S12)/det; cb=(S11*R2-S12*R1)/det
rms=(sum((a[t][2]-ca*(a[t][0]-a[t][1])-cb*a[t][1])**2 for t in ts)/len(ts))**.5
print('R0553 K, %d windows: inst/line = %.3f * O_P + %.3f * W   (rms residual %.0f inst/line)'%(len(ts),ca,cb,rms))
print('  t   R0553: O_P     W   inst/line  work-inst(est)  | R0555 all-P: T_P  inst/line  IPC | ratio R0555/R0553 (inst, cycles)')
for t in (30,35,40,45,300,305,320,330,345):
    o=a[t][0]-a[t][1]; wi=ca*o
    print('%4d  %8.0f %6.0f %9.0f %10.0f        | %9.0f %9.0f %5.2f |  %.3f  %.3f'%(t,o,a[t][1],a[t][2],wi,b[t][0],b[t][2],b[t][2]/b[t][0],b[t][2]/wi,b[t][0]/o))
print()
print('direct IPC where R0553 had (almost) no wait (W < 300 cycles a line) against R0555 all-P at the same t (paced windows include the spin, so R0555 IPC there is a blend):')
for t in sorted(a):
    if 25<=t<=380 and a[t][1]<300:
        o=a[t][0]-a[t][1]
        print('  t=%3d R0553 O_P %6.0f inst/line %7.0f IPC %.2f | R0555 T_P %6.0f inst/line %7.0f IPC %.2f'%(t,o,a[t][2],a[t][2]/o,b[t][0],b[t][2],b[t][2]/b[t][0]))
