#!/usr/bin/env python3
# R0556 Gate 3 instrument (ADR-0036 A4.5, ADR-0037/0026 A2.5; specs/spooky_pictures.md section 5) - NEVER applied to the repository: run_counters.sh
# applies it to a scratch copy only. It adds to one am_chipset.c two counts, printed to stderr when the process exits:
#   LINE blits whose BLTCPT differs from BLTDPT at the BLTSIZE write (and the LINE blits in all), and
#   BPLCON0 writes with BPU = 7 (lores and hires; and the BPLCON0 writes in all),
# both read at am_chipset_custom_write, the one entry the CPU's $DFF000 path and the Copper's MOVE dispatch into. The edits are by pattern
# (exit 1 if a pattern is absent), the same in both trees; nothing else changes, so the run is the tree's run.
#   python3 -I instrument.py <am_chipset.c> <tree label>
import sys
f, label = sys.argv[1], sys.argv[2]
t = open(f, encoding='utf-8').read()
def once(old, new):
    global t
    if t.count(old) < 1:
        sys.exit('instrument: pattern absent in %s: %r' % (f, old[:60]))
    t = t.replace(old, new, 1)
once('#include <string.h>\n', '''#include <string.h>
#include <stdio.h>
#include <stdlib.h>
static unsigned long r0556_line_blits, r0556_line_cd, r0556_con0, r0556_bpu7_lo, r0556_bpu7_hi;
static int r0556_reg;
static void r0556_report(void)
{
    fprintf(stderr, "R0556-COUNTERS tree=%s line_blits=%lu line_bltcpt_ne_bltdpt=%lu bplcon0_writes=%lu bpu7_lores=%lu bpu7_hires=%lu\\n",
            "''' + label + '''", r0556_line_blits, r0556_line_cd, r0556_con0, r0556_bpu7_lo, r0556_bpu7_hi);
}
static void r0556_arm(void)
{
    if (!r0556_reg) { r0556_reg = 1; (void)atexit(r0556_report); }
}
''')
once('''    case AM_CHIPSET_CUSTOM_BLTSIZE:
        blt_start(chipset, value);''', '''    case AM_CHIPSET_CUSTOM_BLTSIZE:
        r0556_arm();
        if ((chipset->blt_con1 & 0x0001u) != 0u) {   /* BLTCON1 bit 0, LINE (node001A); BLT_LINE is defined later in the file */
            r0556_line_blits++;
            if (chipset->blt_pt[2] != chipset->blt_pt[3]) { r0556_line_cd++; }
        }
        blt_start(chipset, value);''')
once('''    case AM_CHIPSET_CUSTOM_BPLCON0:
        /* Stored WHOLE''', '''    case AM_CHIPSET_CUSTOM_BPLCON0:
        r0556_arm();
        r0556_con0++;
        if (((value >> AM_CHIPSET_BPLCON0_BPU_SHIFT) & 7u) == 7u) {
            if ((value & AM_CHIPSET_BPLCON0_HIRES) != 0u) { r0556_bpu7_hi++; } else { r0556_bpu7_lo++; }
        }
        /* Stored WHOLE''')
open(f, 'w', encoding='utf-8').write(t)
