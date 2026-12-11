#!/usr/bin/env python3
"""
R0585 Gate 3 - the COUNTING instrument (spec section 7; goldens_plan section 1): turns a SCRATCH copy of src/machine/am_chipset.c into one that counts, at the
SKIP_CMP block, the taken SKIPs, those over an allowed MOVE, over a non-MOVE word, and over a refused MOVE (= the rule FIRING), and prints
"SKIPSTATS ..." to stderr at exit. Never applied to the worktree; the scratch exporter it builds is not committed. Usage: patch_count_r0585.py <file>
"""
import sys
p = sys.argv[1]
s = open(p, encoding="utf-8").read()
head = '''#include <stdio.h>
#include <stdlib.h>
static unsigned long long r585_taken, r585_move_ok, r585_nonmove, r585_refused;
static void r585_report(void)
{
    fprintf(stderr, "SKIPSTATS taken %llu over_allowed_move %llu over_non_move %llu over_refused_move %llu\\n", r585_taken, r585_move_ok, r585_nonmove, r585_refused);
}
'''
assert s.count('#include "aminds/am_chipset.h"') == 1
s = s.replace('#include "aminds/am_chipset.h"', head + '#include "aminds/am_chipset.h"', 1)
old = "            if (storage == NULL || (next & 0x0001u) != 0u\n"
assert s.count(old) == 1
new = ("            if (r585_taken == 0u) { (void)atexit(r585_report); }\n            r585_taken++;\n"
       "            if ((next & 0x0001u) != 0u) { r585_nonmove++; }\n"
       "            else if (cop_move_allowed(chipset, (uint16_t)(next & 0x01FEu))) { r585_move_ok++; } else { r585_refused++; }\n") + old
s = s.replace(old, new, 1)
open(p, "w", encoding="utf-8").write(s)
