import re,sys
ev='/home/francesco/aminds-build/r0561-scratch/ev/'
desc={1:'the horizon `left = H` (the event tick skipped)',2:'the horizon ignores the chain feed (Timer B enabled, chained, Timer A running disabled)',3:'the horizon ignores Timer B counting E',4:'the horizon uses `counter`, not `counter + 1`',5:'no payment at a CPU read',6:'no payment at a CPU write',7:'the payment after the write',8:'no re-arm after a write',9:'the payment leaves the debt',10:'`am_cia_advance`\'s pure run subtracts one too few',11:'the pure run leaves `pb_pulse`',12:'reset leaves both fields',13:'the barrier hash reads the stored CIAs',14:'the harness\'s exact view ignores the debt (the harness\'s own sensitivity)',16:'the cap raised to 65,535',18:'the horizon armed before the payment and the tick',19:'the horizon keyed on the wrong mask bit (TA against TB\'s)',20:'the evaluated tick before the payment'}
h={}
for f in ['mutants.txt','mutants2.txt']:
    for l in open(ev+f):
        m=re.match(r'M(\d+)\s+seeds differing from the Reference: (\d+) of 100 ; invariant violations: (\d+)',l)
        if m: h[int(m.group(1))]=(int(m.group(2)),int(m.group(3)))
t={}
for l in open(ev+'mutants_titles.txt'):
    m=re.match(r'M(\d+) capricorn_one:(\w+) state_of_the_art:(\w+) workbench_13:(\w+)',l)
    if m: t[int(m.group(1))]=(m.group(2),m.group(3),m.group(4))
rows=[]
rows.append('| mutant | defect | harness: seeds differing (of 100) / invariant violations | titles\' end-state + stream digests (*Capricorn One* / *State of the Art* / *Workbench 1.3*) | caught by |')
rows.append('|---|---|---:|---|---|')
verd={14:'the harness (its own sensitivity check: 100 of 100 seeds differ)',13:'the per-line barrier stream only (group 4; shown on *Workbench 1.3*, 1,500 fields)',12:'**equivalent in effect, proved** (section 7 text); invariant 5 sees it',20:'**equivalent in effect, proved**',16:'invariant 3 (not an output defect)'}
for n in [1,2,3,4,5,6,7,8,9,10,11,12,13,14,16,18,19,20]:
    hh=h.get(n); tt=t.get(n)
    hs='%d / %d'%hh if hh else 'n/a'
    ts=' / '.join(x.lower() for x in tt) if tt else ('(harness-only mutant)' if n==14 else 'n/a')
    if n in verd: v=verd[n]
    elif hh and hh[0]>0 and tt and all(x=='same' for x in tt): v='**the harness alone** (no title\'s digests)'
    elif hh and hh[0]>0: v='the harness and the titles\' digests'
    else: v='?'
    if n==11: v='the harness; no title\'s end-state or stream digest (the per-line hash hashes `pb_pulse`: not run for this mutant)'
    rows.append('| M%d | %s | %s | %s | %s |'%(n,desc[n],hs,ts,v))
print('\n'.join(rows))
