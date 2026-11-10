import re,sys
p='src/machine/am_chipset.c'
s=open(p).read()
names=['BLTCON0','BLTCON1','BLTAFWM','BLTALWM','BLTCPTH','BLTCPTL','BLTBPTH','BLTBPTL','BLTAPTH','BLTAPTL','BLTDPTH','BLTDPTL','BLTCMOD','BLTBMOD','BLTAMOD','BLTDMOD','BLTCDAT','BLTBDAT','BLTADAT']
for n in names:
    k='    case AM_CHIPSET_CUSTOM_%s:\n'%n
    assert s.count(k)==1,n
    s=s.replace(k,k+'        blt_trace_write(chipset, "%s", value);\n'%n)
k='    case AM_CHIPSET_CUSTOM_BLTSIZE:\n'
assert s.count(k)==1
s=s.replace(k,k+'        blt_trace_write(chipset, "BLTSIZE-RESTART", value);\n')
hdr='extern uint32_t am_blt_trace_field; extern int am_blt_trace_on; extern FILE *am_blt_trace_fp;\nstatic void blt_trace_write(const am_chipset_t *chipset, const char *name, uint16_t value);\n'
incs=[m.end() for m in re.finditer(r'^#include.*\n',s,re.M)]
s=s[:incs[-1]]+'#include <stdio.h>\n'+hdr+s[incs[-1]:]
fn='''/* R0557 research trace (scratch only) */
uint32_t am_blt_trace_field = 0u;
int am_blt_trace_on = 0;
FILE *am_blt_trace_fp = NULL;
static const struct am_timing *am_blt_last_timing = NULL;
static uint32_t am_blt_trace_seq = 0u;
static void blt_trace_write(const am_chipset_t *chipset, const char *name, uint16_t value)
{
    if (am_blt_trace_on && am_blt_trace_fp && chipset->blt_busy) {
        fprintf(am_blt_trace_fp, "W f=%u v=%u h=%u %s=%04X row=%u/%u word=%u/%u\\n",
                (unsigned)am_blt_trace_field,
                am_blt_last_timing ? am_blt_last_timing->vpos : 0u,
                am_blt_last_timing ? am_blt_last_timing->hpos : 0u,
                name, value, chipset->blt_row, chipset->blt_height, chipset->blt_word, chipset->blt_width);
    }
}
'''
k='static uint16_t blt_rot16(const am_chipset_t *chipset, uint16_t value, uint8_t count)\n{'
assert s.count(k)==1
s=s.replace(k,fn+k)
k='(uint8_t)((chipset->blt_con0 >> 12) & 0x000Fu));\n    }\n    blt_build_sequence(chipset);\n}\n'
assert s.count(k)==1
tr='''(uint8_t)((chipset->blt_con0 >> 12) & 0x000Fu));
    }
    blt_build_sequence(chipset);
    if (am_blt_trace_on && am_blt_trace_fp) {
        fprintf(am_blt_trace_fp, "S n=%u f=%u v=%u h=%u con0=%04X con1=%04X size=%04X w=%u hgt=%u apt=%05X bpt=%05X cpt=%05X dpt=%05X amod=%04X bmod=%04X cmod=%04X dmod=%04X afwm=%04X alwm=%04X adat=%04X bdat=%04X cdat=%04X dmacon=%04X\\n",
                (unsigned)am_blt_trace_seq, (unsigned)am_blt_trace_field,
                am_blt_last_timing ? am_blt_last_timing->vpos : 0u,
                am_blt_last_timing ? am_blt_last_timing->hpos : 0u,
                chipset->blt_con0, chipset->blt_con1, size, chipset->blt_width, chipset->blt_height,
                (unsigned)chipset->blt_pt[0], (unsigned)chipset->blt_pt[1], (unsigned)chipset->blt_pt[2], (unsigned)chipset->blt_pt[3],
                chipset->blt_mod[0], chipset->blt_mod[1], chipset->blt_mod[2], chipset->blt_mod[3],
                chipset->blt_afwm, chipset->blt_alwm, chipset->blt_adat, chipset->blt_bdat, chipset->blt_cdat, chipset->dmacon);
    }
    am_blt_trace_seq++;
}
'''
s=s.replace(k,tr)
k='static void blt_finish(am_chipset_t *chipset, int *changed)\n{\n'
assert s.count(k)==1
s=s.replace(k,k+'''    if (am_blt_trace_on && am_blt_trace_fp) {
        fprintf(am_blt_trace_fp, "E n=%u f=%u v=%u h=%u zero=%u\\n", (unsigned)(am_blt_trace_seq - 1u), (unsigned)am_blt_trace_field,
                am_blt_last_timing ? am_blt_last_timing->vpos : 0u, am_blt_last_timing ? am_blt_last_timing->hpos : 0u, chipset->blt_zero);
    }
''')
k='    int release = 0;\n\n    chipset->blt_claimed = 0u;\n    chipset->blt_step_kind'
assert s.count(k)==1
s=s.replace(k,'    int release = 0;\n\n    am_blt_last_timing = timing;\n    chipset->blt_claimed = 0u;\n    chipset->blt_step_kind')
open(p,'w').write(s)
p='tools/refexport/refexport.c'
s=open(p).read()
k='static void write_ppm(const rx_state_t *s, const char *dir, uint32_t field)\n{'
add=open('/home/francesco/aminds-build/r0556-research/wt/tools/refexport/refexport.c').read()
a=add.index('extern uint32_t am_blt_trace_field')
b=add.index('static void write_ppm')
s=s.replace(k,add[a:b]+k)
old='            if (opt->frames_dir && opt->frames_every && (s->field % opt->frames_every) == 0u) write_ppm(s, opt->frames_dir, s->field);\n'
assert old in s
new='''            if (opt->frames_dir && ((opt->frames_every && (s->field % opt->frames_every) == 0u) || rx_in_fwindow(s->field))) write_ppm(s, opt->frames_dir, s->field);
            am_blt_trace_field = s->field + 1u; am_blt_trace_on = rx_in_window(s->field + 1u); if (am_blt_trace_on && !am_blt_trace_fp) am_blt_trace_fp = fopen(getenv("RX_BLT_TRACE") ? getenv("RX_BLT_TRACE") : "/dev/null", "w");
'''
s=s.replace(old,new)
open(p,'w').write(s)
