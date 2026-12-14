#!/usr/bin/env python3
"""
R0591 Gate 3 - the COUNTING instrument (spec section 5; goldens_plan section 1): turns a SCRATCH copy of src/machine/am_memory.c into one that counts, at the decode gate of
custom_reg_for_cycle, the accesses that reach the bank OUTSIDE the register page $DFF000-$DFF1FF (the cycles the rule changes), by direction and by whether they select a
register, and the highest page seen; it prints "MIRSTATS ..." to stderr at exit (nothing when there was none). Never applied to the worktree; the scratch exporter it builds is not
committed. Usage: patch_count_r0591.py <file>
"""
import sys
p = sys.argv[1]
s = open(p, encoding="utf-8").read()
head = '''#include <stdio.h>
#include <stdlib.h>
static unsigned long long r591_rd, r591_wr, r591_first_set;
static unsigned r591_last_addr;
static void r591_report(void)
{
    fprintf(stderr, "MIRSTATS reads %llu writes %llu last_address $%06X\\n", r591_rd, r591_wr, r591_last_addr);
}
'''
assert s.count('#include "aminds/am_memory.h"') == 1
s = s.replace('#include "aminds/am_memory.h"', '#include "aminds/am_memory.h"\n' + head, 1)
old = "    if ((masked & 0x00FF0000u) != 0x00DF0000u) {"
assert s.count(old) == 1
i = s.index(old)
j = s.index("        return 0;\n    }\n", i) + len("        return 0;\n    }\n")
new = ("    if ((masked & 0x00FFFE00u) != 0x00DFF000u) {\n"
       "        if (r591_first_set == 0u) { r591_first_set = 1u; (void)atexit(r591_report); }\n"
       "        if (is_write) { r591_wr++; } else { r591_rd++; }\n"
       "        r591_last_addr = masked;\n"
       "    }\n")
s = s[:j] + new + s[j:]
open(p, "w", encoding="utf-8").write(s)
