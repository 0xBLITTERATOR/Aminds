#!/usr/bin/env bash
# read_row2_blade_r0591.sh - the Gate 4 reading of the sitting's second row in ONE command (R0591, run sheet): the board Oracle (tools/board_compare_exit.sh, which writes the
# comparison and its EXIT line), the felt check (felt_blade_r0591.sh, over the n fields the comparison passed) and the reader (read_h_blade_r0591.py). Writes <capture minus .log>.cmp.out
# and .felt.out next to the capture. Exit: the reader's (0 PASS, 1 FAIL, 3 INVALID, 2 unreadable).
# Usage: [CMP_DIR=<build-r0591-cmp>] [BASE_RX=<base refexport_new>] [R0591_ROM=<rom>] bash read_row2_blade_r0591.sh <capture.log>
set -u
CAP="${1:?capture log}"; HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "$HERE/../../../.." && pwd)"
D="${CMP_DIR:-/home/francesco/aminds-build/r0591-g3/images/out.build/build-r0591-cmp}"
BASE_RX="${BASE_RX:-/home/francesco/aminds-build/r0591-g3/images/out.build/build-r0591-base/b/refexport_new}"
ROM="${R0591_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
ADF="/home/francesco/Amiga_Floppy/Blade Warrior (1989)(ImageWorks)[cr FLT][t Goonies].adf"
B="${CAP%.log}"
REFEXPORT_NEW="$D/refexport_new" REFEXPORT_XD="$D/refexport_xd" ORACLE="$D/oracle" bash "$ROOT/tools/board_compare_exit.sh" "$CAP" "$ROM" "$ADF" > "$B.cmp.out" 2>&1
tail -3 "$B.cmp.out" | cut -c1-200
N="$(sed -n 's/.*PASS over \([0-9]*\) fields.*/\1/p' "$B.cmp.out" | tail -1)"
rm -f "$B.felt.out"
if [ -n "$N" ]; then bash "$HERE/felt_blade_r0591.sh" "$CAP" "$N" "$BASE_RX" "$D/refexport_new" "$ROM" "$ADF" "$B.felt.out" > /dev/null 2>&1; cat "$B.felt.out" 2>/dev/null; fi
python3 -I -B "$HERE/read_h_blade_r0591.py" "$CAP" "$B.cmp.out" "$B.felt.out"
