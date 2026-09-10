# R0450 Gate 3 - the mutation run behind the structural clauses (6)/(7) and
# the white-box assertion. Kept as the record of exactly what was mutated;
# W and R are the session's scratch paths (a scratch build directory and
# the release worktree) and must be edited to re-run it. Each mutant is a
# copy of src/machine outside the repository tree with ONE edit to
# am_chipset.c, compiled with the default configuration's flags into a
# scratch library; check_blitter_structure.sh, test_blitter_line_kickstart
# and test_blitter are then run against it. Output: gate3_mutation_run.txt.
import os,subprocess,shutil,sys
W='/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/r0450_work'
R='/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/wt-r0450'
ASSIGN='''    if ((chipset->blt_con1 & BLT_LINE) != 0u) {
        chipset->blt_a_hold =
            blt_rot16(chipset, chipset->blt_adat, (uint8_t)((chipset->blt_con0 >> 12) & 0x000Fu));
    }
    blt_build_sequence(chipset);'''
DSTEP='''            chipset->blt_pt[3] = (uint32_t)((uint32_t)((int32_t)chipset->blt_pt[3] + cm)
                                            & AM_CHIPSET_BPL_PT_MASK);'''
M={
 'M1 D steps by BLTDMOD again (the ratified rendering)': (DSTEP, DSTEP.replace('+ cm)','+ (vert_up ? -blt_modulo(chipset->blt_mod[3]) : blt_modulo(chipset->blt_mod[3])))')),
 'M2 the blt_start assignment removed (the ratified rendering)': (ASSIGN, '    blt_build_sequence(chipset);'),
 'M3 a second, behaviour-neutral blt_a_hold assignment in blt_start': (ASSIGN, ASSIGN.replace('    }\n    blt_build_sequence','    } else {\n        chipset->blt_a_hold = chipset->blt_a_hold;\n    }\n    blt_build_sequence')),
 'M4 the assignment made unconditional (AREA too)': (ASSIGN, '''    chipset->blt_a_hold =
        blt_rot16(chipset, chipset->blt_adat, (uint8_t)((chipset->blt_con0 >> 12) & 0x000Fu));
    blt_build_sequence(chipset);'''),
 'M5 the wrong count: BSH (BLTCON1 15-12) instead of START': (ASSIGN, ASSIGN.replace('chipset->blt_con0 >> 12','chipset->blt_con1 >> 12')),
 'M6 a harmless read of blt_mod[3] in blt_line_pixel': (DSTEP, DSTEP+'\n            (void)chipset->blt_mod[3];'),
 'M7 the rotation LEFT instead of blt_rot16 (inline, one assignment)': (ASSIGN, '''    if ((chipset->blt_con1 & BLT_LINE) != 0u) {
        uint8_t n = (uint8_t)((chipset->blt_con0 >> 12) & 0x000Fu);
        chipset->blt_a_hold = (uint16_t)((n == 0u) ? chipset->blt_adat
            : (uint16_t)(((uint32_t)chipset->blt_adat << n) | ((uint32_t)chipset->blt_adat >> (16u - n))));
    }
    blt_build_sequence(chipset);'''),
 'M8 rotating the moving bit (blt_a_hold) instead of blt_adat': (ASSIGN, ASSIGN.replace('chipset->blt_adat,','chipset->blt_a_hold,')),
 'M9 START taken from blt_con0 bits 11-8 (the USE nibble)': (ASSIGN, ASSIGN.replace('chipset->blt_con0 >> 12','chipset->blt_con0 >> 8')),
}
CF='-g -std=c17 -Wall -Wextra -Werror'.split()
rows=[]
for name,(old,new) in M.items():
    tag=name.split()[0]; d=f'{W}/mut/{tag}'
    shutil.rmtree(d,ignore_errors=True); os.makedirs(d+'/src/machine'); os.makedirs(d+'/tests')
    for f in os.listdir(R+'/src/machine'): shutil.copy(R+'/src/machine/'+f, d+'/src/machine/'+f)
    os.symlink(R+'/include', d+'/include'); shutil.copy(R+'/tests/check_blitter_structure.sh', d+'/tests/')
    p=d+'/src/machine/am_chipset.c'; s=open(p).read(); assert s.count(old)==1,name; s=s.replace(old,new); open(p,'w').write(s)
    objs=[]
    ok=True
    for f in ['am_bus.c','am_chipset.c','am_cia.c','am_cpu.c','am_kbd_model.c','am_machine.c','am_memory.c','am_timing.c']:
        o=d+'/'+f+'.o'; r=subprocess.run(['gcc']+CF+['-I',d+'/include','-c',d+'/src/machine/'+f,'-o',o],capture_output=True,text=True)
        if r.returncode: print(name,'COMPILE FAIL',r.stderr[:500]); ok=False
        objs.append(o)
    subprocess.run(['ar','rcs',d+'/lib.a']+objs,check=True)
    st=subprocess.run(['bash','tests/check_blitter_structure.sh'],cwd=d,capture_output=True,text=True)
    fails=[l for l in st.stdout.split('\n') if '[FAIL]' in l]
    c6 = 'FAIL' if any('blt_line_pixel' in l for l in fails) else 'pass'
    c7 = 'FAIL' if any('blt_start assigns' in l for l in fails) else 'pass'
    other = [l for l in fails if 'blt_line_pixel' not in l and 'blt_start assigns' not in l]
    for t,src in (('tlk',R+'/tests/machine/test_blitter_line_kickstart.c'),('tb',R+'/tests/machine/test_blitter.c')):
        subprocess.run(['gcc','-O1','-std=c17','-I',R+'/include',f'-DAM_SOURCE_DIR="{R}"','-o',d+'/'+t,src,d+'/lib.a','-lm'],check=True)
    r1=subprocess.run([d+'/tlk'],capture_output=True,text=True); r2=subprocess.run([d+'/tb'],capture_output=True,text=True)
    tf=[l.strip()[:90] for l in r1.stdout.split('\n') if '[FAIL]' in l]
    wb=[l for l in tf if 'BEFORE the first step' in l or 'white' in l.lower() or l.startswith('[FAIL] LINE') or l.startswith('[FAIL] AREA') or l.startswith('[FAIL] *** AREA') or l.startswith('[FAIL] *** LINE')]
    progs=[l for l in tf if l.startswith('[FAIL] #')]
    tbf=sum(1 for l in r2.stdout.split('\n') if '[FAIL]' in l)
    rows.append((name,c6,c7,len(other),len(tf),len(progs),len(wb),tbf))
    print(f'{name}\n  structural (6)={c6} (7)={c7} other-structural-fails={len(other)} | test_blitter_line_kickstart FAILs={len(tf)} (ROM programs {len(progs)}, white-box {len(wb)}) | test_blitter FAILs={tbf}')
    for l in tf: 
        if not l.startswith('[FAIL] #'): print('     ',l)
