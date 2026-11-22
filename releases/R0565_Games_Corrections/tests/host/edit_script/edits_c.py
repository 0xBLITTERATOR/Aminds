import sys
root = sys.argv[1]
import os as _os; exec(open(_os.path.join(_os.path.dirname(_os.path.abspath(__file__)), "edit_lib.py")).read())
edit("src/machine/am_memory.c", """    { 0x000000u, 0x07FFFFu, AM_MEMORY_REGION_CHIP, AM_BUS_ACCESS_ARBITRATED },       /* F-M1 rows 1-2: 512 KB chip (reference config) */
    /* $080000-$0FFFFF Extended chip: deliberately undecoded on the A500
     * reference configuration (ADR-0016 D1) -> UNMAPPED fall-through. */""",
"""    { 0x000000u, 0x1FFFFFu, AM_MEMORY_REGION_CHIP, AM_BUS_ACCESS_ARBITRATED },       /* F-M1 rows 1-2: 512 KB chip repeated through $1FFFFF (ADR-0016 A1, CC-46) */
    /* [R0565 (ADR-0016 Amendment A1, RATIFIED 2026-11-22; CC-46): the
     * two lines that stood here read "$080000-$0FFFFF Extended chip:
     * deliberately undecoded on the A500 reference configuration
     * (ADR-0016 D1) -> UNMAPPED fall-through." H-M2 is re-decided for
     * $080000-$1FFFFF only: with 512 KB of chip RAM a CPU access there
     * (and an untimed storage access, A1.2 item 2) is chip RAM at
     * address AND $7FFFF - node00D3 names the range chip RAM's ("08 0000
     * - 0F FFFF 512K Extended chip RAM"; "10 0000 - 1F FFFF Reserved"),
     * both emulators repeat it, Toki's trainer runs from $0F0000. The
     * offset mask is resolve_cycle's, below; the reset overlay stays at
     * $000000-$03FFFF only (resolve_timed_cycle, H-M6; WinUAE's dissent
     * is R-CHIP-OVL).] */""")
edit("src/machine/am_memory.c", """        if (masked >= k_window_table[i].base && masked <= k_window_table[i].limit) {
            r.kind = k_window_table[i].kind;
            r.offset = masked - k_window_table[i].base;
            r.cls = k_window_table[i].cls;
            return r;
        }""", """        if (masked >= k_window_table[i].base && masked <= k_window_table[i].limit) {
            r.kind = k_window_table[i].kind;
            r.offset = masked - k_window_table[i].base;
            /* R0565 (ADR-0016 A1, CC-46): the CHIP row spans $000000-$1FFFFF and
             * its 512 KB repeat - the offset is the address AND $7FFFF. One
             * masking expression, so the table stays the one spelling of the map. */
            if (r.kind == AM_MEMORY_REGION_CHIP) {
                r.offset &= (AM_MEMORY_CHIP_SIZE - 1u);
            }
            r.cls = k_window_table[i].cls;
            return r;
        }""")
print("C ok", root)
