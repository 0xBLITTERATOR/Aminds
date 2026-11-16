#!/usr/bin/env python3
"""R0559 Gate 0, revision 2: the mutants of prototype E2 (the non-mutating barrier), read by (1) the audio differential harness (observing after every write
and after every tick, with the draft's invariants checked), and (2) the titles: the end-state and stream digests (-d, 2,500 fields) and the per-line barrier
stream with groups (oracle barriers, 1,200 fields) on Capricorn One, State of the Art and Spooky Town.  usage: mutants2.py <out> [only-name-prefix]"""
import subprocess, sys, os, shutil, re
S='/home/francesco/aminds-build/r0559b'; os.chdir(S)
env=dict(os.environ, TMPDIR='/home/francesco/aminds-build/r0559b-tmp')
ROM='/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom'; F='/home/francesco/Amiga_Floppy'
T={'capricorn_one':F+'/Capricorn One (Cydonia).adf','state_of_the_art':F+'/State of the Art (Spaceballs).adf','spooky_town':F+'/spooky_town_fixed.adf'}
OUT=sys.argv[1]; ONLY=sys.argv[2] if len(sys.argv)>2 else None
def run(cmd,**k): return subprocess.run(cmd,shell=True,capture_output=True,text=True,env=env,**k)
def log(s): open(OUT,'a').write(s+'\n')
pc=open('e2-src/src/machine/am_chipset.c').read(); pm=open('e2-src/src/machine/am_machine.c').read()
shutil.rmtree('mut-src',ignore_errors=True); shutil.copytree('e2-src','mut-src'); os.makedirs('b_mut',exist_ok=True)
run('cmake -S mut-src -B b_mut -DCMAKE_BUILD_TYPE=Release')
# references
run('taskset -c 3 ./b_base/ad_ref 1 400 200000 w/m_ref.t')
base={}
for t,a in T.items():
    d=run('taskset -c 3 ./b_base/bench_bus %s "%s" 2500 100000 -d | awk \'/TOTAL/{print $13,$15}\''%(ROM,a)).stdout.strip()
    st='--stages golden/%s/stages.txt'%t if os.path.isdir('base-src/golden/'+t) else ''
    run('cd base-src && taskset -c 3 ../b_base/refexport_new --rom %s --adf "%s" --fields 1200 %s --title %s --commit scratch --out ../w/mb.man --barriers ../w/mb.%s.bar --barrier-groups'%(ROM,a,st,t,t))
    base[t]=d
def mutate(f,old,new,count=1):
    p='mut-src/src/machine/'+f; src=(pc if f=='am_chipset.c' else pm)
    assert old in src, old
    open('mut-src/src/machine/am_chipset.c','w').write(pc); open('mut-src/src/machine/am_machine.c','w').write(pm)
    open(p,'w').write(src.replace(old,new) if count==0 else src.replace(old,new,count))
W1="            && (unsigned)((unsigned)timing->hpos - (unsigned)AM_CHIPSET_AUD_SLOT0) > 6u) {"
FL="        am_chipset_aud_flush(chipset);   /* r0559 E */\n"
M=[
('M0 control: a comment-only change','am_chipset.c',"/* r0559 E */","/* r0559 E (control) */",0),
('M1 the slot window removed (a service missed)','am_chipset.c',W1,"            && ((unsigned)((unsigned)timing->hpos - (unsigned)AM_CHIPSET_AUD_SLOT0) > 6u || 1u)) {",1),
('M2 left = min (the arc one colour clock late)','am_chipset.c',"? m - 1u : 0u;","? m : 0u;",1),
('M3 DMACON clause: no payment','am_chipset.c',FL+"        chipset->aud_lazy_left = 0u;\n        chipset->aud_quiet = 0u;","        chipset->aud_lazy_left = 0u;\n        chipset->aud_quiet = 0u;",1),
('M4 AUDx case: no payment','am_chipset.c',FL+"        chipset->aud_lazy_left = 0u;\n        chipset->aud_quiet &=","        chipset->aud_lazy_left = 0u;\n        chipset->aud_quiet &=",1),
('M5 writes do not clear the horizon (R0545 first-version bug)','am_chipset.c',"        chipset->aud_lazy_left = 0u;\n        chipset->aud_quiet","        chipset->aud_quiet",0),
('M6 the payment leaves the debt (a double payment)','am_chipset.c',"        chipset->aud_lazy_debt = 0u;\n    }\n}","    }\n}",1),
('M7 the payment also decrements quiet channels','am_chipset.c',"if ((chipset->aud_quiet & (uint8_t)(1u << c)) == 0u) { chipset->aud_percnt[c] = (uint16_t)(chipset->aud_percnt[c] - d); }\n        }\n        chipset->aud_lazy_debt","chipset->aud_percnt[c] = (uint16_t)(chipset->aud_percnt[c] - d);\n        }\n        chipset->aud_lazy_debt",1),
("M8 the barrier hashes the stored counter, not the exact one",'am_machine.c',"r0559_pc[i] = am_chipset_aud_percnt(cs, i);","r0559_pc[i] = cs->aud_percnt[i];",1),
('M9 reset leaves the debt and the horizon','am_chipset.c',"    chipset->aud_lazy_debt = 0u; chipset->aud_lazy_left = 0u;   /* r0559 E */\n","",1),
('M10 counter 0 admitted to the horizon','am_chipset.c'," || chipset->aud_percnt[c] == 0u) { ok = 0; break; }",") { ok = 0; break; }",1),
('M11 horizon from the largest counter, not the smallest','am_chipset.c',"if (chipset->aud_percnt[c] < m) { m = chipset->aud_percnt[c]; }","if (m == UINT32_MAX || chipset->aud_percnt[c] > m) { m = chipset->aud_percnt[c]; }",1),
('M13 AUDx case: the payment after the quiet-bit clear (the reviewer\'s ordering)','am_chipset.c',FL+"        chipset->aud_lazy_left = 0u;\n        chipset->aud_quiet &= (uint8_t)~(uint8_t)(1u << channel);\n","        chipset->aud_lazy_left = 0u;\n        chipset->aud_quiet &= (uint8_t)~(uint8_t)(1u << channel);\n"+FL,1),
('M14 the accessor ignores the debt','am_chipset.c',"v = (uint16_t)(v - chipset->aud_lazy_debt);","v = v;",1),
('M16 the window narrowed by one at the top ($13, channel 3\'s slot)','am_chipset.c',W1,W1.replace("> 6u","> 5u"),1),
('M17 the accessor charges quiet channels too','am_chipset.c',"if ((chipset->aud_quiet & (uint8_t)(1u << channel)) == 0u) { v =","{ v =",1),
]
log("# mutants of prototype E2 (non-mutating barrier); harness: 400 seeds x 200,000 colour clocks vs the Reference's trace, observing after every write and every tick, invariants checked; titles: digests (-d 2500 fields) and per-line barrier stream with groups (1200 fields)")
for name,f,old,new,cnt in M:
    if ONLY and not name.startswith(ONLY): continue
    mutate(f,old,new,cnt)
    r=run('make -C b_mut -j3 aminds_machine refexport_new')
    if r.returncode: log(name+': BUILD FAIL '+r.stdout[-300:]+r.stderr[-300:]); continue
    run('gcc -O3 -DR0559_LAZY -Imut-src/include tools/bench_bus.c b_mut/libaminds_machine.a -lm -lrt -o b_mut/bench_bus')
    run('gcc -O2 -DR0559_LAZY -Imut-src/include tools/audio_diff.c b_mut/libaminds_machine.a -lm -o b_mut/ad')
    o=run('taskset -c 3 ./b_mut/ad 1 400 200000 w/m_mut.t').stdout
    inv=re.search(r'violations.*?: (\d+)',o); inv=inv.group(1) if inv else '?'
    if subprocess.run('cmp -s w/m_ref.t w/m_mut.t',shell=True).returncode==0: hr='trace identical'
    else:
        L=run('LC_ALL=C cmp w/m_ref.t w/m_mut.t').stdout; mm=re.search(r'line (\d+)',L); hr='CAUGHT at trace line %s'%(mm.group(1) if mm else '?')
    hr+='; invariant violations %s'%inv
    cells=[]
    for t,a in T.items():
        d=run('taskset -c 3 ./b_mut/bench_bus %s "%s" 2500 100000 -d | awk \'/TOTAL/{print $13,$15}\''%(ROM,a)).stdout.strip()
        st='--stages golden/%s/stages.txt'%t if os.path.isdir('base-src/golden/'+t) else ''
        run('cd base-src && taskset -c 3 ../b_mut/refexport_new --rom %s --adf "%s" --fields 1200 %s --title %s --commit scratch --out ../w/mm.man --barriers ../w/mm.%s.bar --barrier-groups'%(ROM,a,st,t,t))
        ob=run('./b_base/oracle barriers --a w/mb.%s.bar --b w/mm.%s.bar'%(t,t)).stdout.strip().splitlines()
        ob=ob[-1] if ob else '?'
        mm=re.search(r'barrier (\d+)',ob)
        cells.append('%s: digests %s; hash %s'%(t,'same' if d==base[t] else 'DIFF','PASS' if 'PASS' in ob else 'FAIL at barrier %s'%(mm.group(1) if mm else '?')))
        os.remove('w/mm.%s.bar'%t)
    log('%s | harness: %s | %s'%(name,hr,' | '.join(cells)))
log('done')
