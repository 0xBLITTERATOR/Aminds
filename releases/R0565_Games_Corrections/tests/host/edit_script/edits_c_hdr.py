import sys
root = sys.argv[1]
import os as _os; exec(open(_os.path.join(_os.path.dirname(_os.path.abspath(__file__)), "edit_lib.py")).read())
edit("include/aminds/am_memory.h", """ *   - TWO STORAGE WINDOWS: 512 KB chip RAM at $000000-$07FFFF and the
 *     256 KB System ROM at $FC0000-$FFFFFF (AHRM Appendix D, node00D3,
 *     research record F-M1). The interim store and its range check are
 *     RETIRED - AM_MEMORY_INTERIM_SIZE has no successor alias.""", """ *   - TWO STORAGE WINDOWS: 512 KB chip RAM at $000000-$07FFFF and the
 *     256 KB System ROM at $FC0000-$FFFFFF (AHRM Appendix D, node00D3,
 *     research record F-M1). The interim store and its range check are
 *     RETIRED - AM_MEMORY_INTERIM_SIZE has no successor alias.
 *     [R0565 (ADR-0016 Amendment A1, RATIFIED 2026-11-22; CC-46): the
 *     chip window is decoded through $1FFFFF - $080000-$1FFFFF repeats
 *     the 512 KB at address AND $7FFFF, class ARBITRATED, for the CPU
 *     and the untimed storage helpers alike; the reset overlay stays at
 *     $000000-$03FFFF. H-M2 ("no mirrors") is re-decided for that range
 *     only.]""")
print("C hdr ok", root)
