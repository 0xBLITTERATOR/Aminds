import sys, re
d = sys.argv[1]
def edit(path, old, new, count=1):
    s = open(path).read()
    assert s.count(old) >= 1, (path, old[:60])
    s = s.replace(old, new, count)
    open(path, 'w').write(s)
m = d + '/src/machine/am_machine.c'
edit(m, '    status = am_chipset_ipl(&machine->chipset, &level);\n',
 '    { extern const struct am_timing *g_pr_timing; extern unsigned g_pr_pc; g_pr_timing = &machine->timing; g_pr_pc = machine->cpu.pc; }\n    status = am_chipset_ipl(&machine->chipset, &level);\n')
edit(m, '        if (taken) {\n',
 '        if (taken) {\n            { extern FILE *g_pr_f; extern unsigned g_pr_pc; if (g_pr_f) fprintf(g_pr_f, "T %llu %u %u %u pc=%06X lvl=%u sr=%04X\\n", (unsigned long long)machine->timing.cck, (unsigned)machine->timing.frame, (unsigned)machine->timing.vpos, (unsigned)machine->timing.hpos, g_pr_pc, (unsigned)level, 0u); }\n')
s = open(m).read()
s = '#include <stdio.h>\nFILE *g_pr_f = 0; const struct am_timing *g_pr_timing = 0; unsigned g_pr_pc = 0; int g_pr_cop = 0;\n' + s
open(m, 'w').write(s)
c = d + '/src/machine/am_chipset.c'
edit(c, '    (void)am_chipset_custom_write_offset(chipset, offset, chipset->cop_ir2);',
 '    { extern int g_pr_cop; g_pr_cop = 1; (void)am_chipset_custom_write_offset(chipset, offset, chipset->cop_ir2); g_pr_cop = 0; }')
# log INTREQ/INTENA writes at the SET/CLR tail: find the derive_ipl after the PORTS/EXTER re-set
old = '''        if (chipset->cia_b.irq_line != 0u) { chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_EXTER); }
    }
'''
s = open(c).read(); i = s.index(old) + len(old)
j = s.index('derive_ipl', i); k = s.index(';', j) + 1
call = s[j:k]
s = s[:j] + '{ uint8_t pr_b = chipset->ipl; ' + call + ' { extern FILE *g_pr_f; extern const struct am_timing *g_pr_timing; extern unsigned g_pr_pc; extern int g_pr_cop; if (g_pr_f && (reg == (uint8_t)AM_CHIPSET_CUSTOM_INTREQ || reg == (uint8_t)AM_CHIPSET_CUSTOM_INTENA)) fprintf(g_pr_f, "W %llu %u %u %u %s %s %04X ipl %u->%u pc=%06X\\n", g_pr_timing ? (unsigned long long)g_pr_timing->cck : 0ull, g_pr_timing ? (unsigned)g_pr_timing->frame : 0u, g_pr_timing ? (unsigned)g_pr_timing->vpos : 0u, g_pr_timing ? (unsigned)g_pr_timing->hpos : 0u, g_pr_cop ? "COP" : "CPU", reg == (uint8_t)AM_CHIPSET_CUSTOM_INTREQ ? "INTREQ" : "INTENA", (unsigned)value, (unsigned)pr_b, (unsigned)chipset->ipl, g_pr_pc); } }' + s[k:]
if '#include <stdio.h>' not in s[:2000]: s = '#include <stdio.h>\n' + s
open(c, 'w').write(s)
# open the log from refexport main via env
r = d + '/tools/refexport/refexport_main.c'
edit(r, 'int main(int argc, char **argv) {\n', 'int main(int argc, char **argv) {\n    { extern FILE *g_pr_f; const char *p = getenv("PROBE_LOG"); if (p) g_pr_f = fopen(p, "w"); }\n')
s = open(r).read()
if '#include <stdlib.h>' not in s: s = '#include <stdlib.h>\n' + s
open(r, 'w').write(s)
