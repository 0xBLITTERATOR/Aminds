# R0563 Gate 0 (scratch only): the two probe additions made after addprobe.py.
# usage: addprobe_extra.py DIR [c3]   - DIR is a scratch copy of reference/{src,include} + tools/refexport
# (1) every custom write in the frame named by PROBE_FRAME is logged as a C line (both builds);
# (2) on the C3 build, every poll whose level C3 holds back is logged as an H line.
import sys
d = sys.argv[1]
p = d + '/src/machine/am_chipset.c'; s = open(p).read()
old = 'am_status_t am_chipset_custom_write(am_chipset_t *chipset, uint8_t reg, uint16_t value)\n{\n'
assert s.count(old) == 1
s = s.replace(old, old + '    { extern FILE *g_pr_f; extern const struct am_timing *g_pr_timing; extern unsigned g_pr_pc; extern int g_pr_cop; extern long g_pr_fsel; if (g_pr_f && g_pr_timing && (long)g_pr_timing->frame == g_pr_fsel) fprintf(g_pr_f, "C %llu %u %u %u %s reg=%02X val=%04X pc=%06X\\n", (unsigned long long)g_pr_timing->cck, (unsigned)g_pr_timing->frame, (unsigned)g_pr_timing->vpos, (unsigned)g_pr_timing->hpos, g_pr_cop ? "COP" : "CPU", (unsigned)reg, (unsigned)value, g_pr_pc); }\n')
open(p, 'w').write(s)
p = d + '/src/machine/am_machine.c'; s = open(p).read()
s = s.replace('int g_pr_cop = 0;\n', 'int g_pr_cop = 0; long g_pr_fsel = -1;\n', 1)
if len(sys.argv) > 2 and sys.argv[2] == 'c3':
    old = 'if (g_c2_change_cck + (unsigned long long)C2_L > sample) level = (uint8_t)(g_c2_old | machine->bus.external_ipl);'
    new = 'if (g_c2_change_cck + (unsigned long long)C2_L > sample) { uint8_t pr_l = (uint8_t)(g_c2_old | machine->bus.external_ipl); { extern FILE *g_pr_f; extern unsigned g_pr_pc; if (g_pr_f && pr_l != level) fprintf(g_pr_f, "H %llu %u %u %u pc=%06X held %u (now %u) change@%llu sample@%llu stopped=%d\\n", (unsigned long long)machine->timing.cck, (unsigned)machine->timing.frame, (unsigned)machine->timing.vpos, (unsigned)machine->timing.hpos, g_pr_pc, (unsigned)pr_l, (unsigned)level, g_c2_change_cck, sample, (int)machine->cpu.stopped); } level = pr_l; }'
    assert s.count(old) == 1; s = s.replace(old, new)
open(p, 'w').write(s)
p = d + '/tools/refexport/refexport_main.c'; s = open(p).read()
s = s.replace('if (p) g_pr_f = fopen(p, "w"); }', 'if (p) g_pr_f = fopen(p, "w"); { extern long g_pr_fsel; const char *q = getenv("PROBE_FRAME"); if (q) g_pr_fsel = atol(q); } }', 1)
open(p, 'w').write(s)
