#!/usr/bin/env bash
# R0580 (specs/right_edge.txt RE-11.1-RE-11.6, T-GOLD; reference/README.md "The procedure", step 6; R0565's goldens_r0565.sh shape) - REGENERATE AND COMPARE.
#   1. THE VARIANTS (RE-11.5, the decomposition), scratch builds of this checkout's reference/ with the gcc line of docs/gate0/tools/refbuild.txt, never
#      committed, each carrying tests/host/tools/gate3_probe.py.txt (per-field band hashes; it measures and changes nothing):
#        B15  the corrected Reference itself (the value, AM_DEN_PICTURE_END_P 15);
#        B30  the same compiled with -DAM_DEN_PICTURE_END_P=30u (the #ifndef admits it; R-B30, with the gate);
#        noV  without RE-3's carry: every period takes its own line's vertical state (step 4 and the quiet run's segment test) (R-noV);
#        noS  without RE-4: the sprite comparator is handed p instead of c (R-noS).
#        nVT  B15 plus a line log (PROBE_VT): the global line number of every line whose latched vertical state of the line before (den_vprev) differs
#             from its own at hpos 0 - the lines where RE-3's carry acts; it measures and changes nothing (its F lines are checked equal to B15's).
#             [Gate 3, 2026-12-05, G3-F6: added after the first run read R-noV in rows other than 0 and 308; check (6) proves with it that R-noV
#              differs from B15 ONLY where the carry acts, and prints the literal row set beside it for his answer.]
#      Exports with --rows (per-row hashes): B15 and noS on the four Oracle titles (State of the Art, Capricorn One, Workbench 1.3, Spooky Town),
#      B30, noV and nVT on State of the Art.
#   2. THE CLEAN EXPORTS: the corrected Reference of <build-dir> (its refexport), each golden title's --title, --stages (golden/<t>/stages.txt) and
#      length, --commit <commit>.
#   3. THE CHECKS: goldens_r0580_check.py (RE-11.2 to RE-11.5). Only if every check holds does --write replace golden/state_of_the_art/manifest.txt
#      (the one golden predicted to change; capricorn_one and workbench_13 must come out byte-identical but for the machine line).
# At most two exports at once; nice -n 19; ROM and ADFs read in place, never copied; nothing ADF-derived is committed (the rows stay in <scratch-dir>).
# Usage: goldens_r0580.sh <build-dir> <scratch-dir> <commit> [--write]
set -u
B="$(cd "${1:?build dir}" && pwd)"; S="${2:?scratch dir}"; mkdir -p "$S"; S="$(cd "$S" && pwd)"; C="${3:?commit}"; WRITE="${4:-}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
export TMPDIR="${TMPDIR:-/home/francesco/aminds-build/tmp}"
adf_of() { case "$1" in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";;
                       workbench_13) echo "$F/Wb13_1.adf";; spooky) echo "$F/spooky_town_fixed.adf";; esac; }
fields_of() { case "$1" in state_of_the_art) echo 12800;; capricorn_one) echo 12000;; workbench_13) echo 6000;; spooky) echo 18500;; esac; }
mkdir -p "$S/runs" "$S/gen"
echo '#define AM_BUILD_ID "r0580-gate3-goldens-variant"' > "$S/gen/am_build_identity.h"
for v in B15 B30 noV noS nVT; do
    T="$S/$v"
    if [ ! -x "$T/refexport" ]; then
        rm -rf "$T"; mkdir -p "$T/tools"
        cp -r "$ROOT/reference/src" "$ROOT/reference/include" "$T/"; cp -r "$ROOT/tools/refexport" "$T/tools/"
        python3 -I "$HERE/tools/gate3_probe.py.txt" "$T" > /dev/null || { echo "  [FAIL] probe $v"; exit 1; }
        DEF=()
        case "$v" in
        B30) DEF=(-DAM_DEN_PICTURE_END_P=30u) ;;
        noV) python3 -I - "$T/src/machine/am_chipset.c" <<'EOF' || exit 1
import sys
p = sys.argv[1]; s = open(p).read()
a = '        vert = (p < AM_DEN_PICTURE_END_P) ? (int)chipset->den_vprev : vertical_open;\n'
b = '    int vert = (a < AM_DEN_PICTURE_END_P) ? (int)vprev : vertical_open;\n'
assert s.count(a) == 1 and s.count(b) == 1
s = s.replace(a, '        vert = vertical_open;   /* R-noV */\n').replace(b, '    int vert = vertical_open; (void)vprev; (void)a;   /* R-noV */\n')
open(p, 'w').write(s)
EOF
            ;;
        nVT) python3 -I - "$T/src/machine/am_chipset.c" <<'EOF' || exit 1
import sys
p = sys.argv[1]; s = open(p).read()
a = '    chipset->den_vlast = (uint8_t)vertical_open;\n\n    /*\n     * STEPS 1, 2 AND 3'
assert s.count(a) == 1
s = s.replace(a, '    chipset->den_vlast = (uint8_t)vertical_open;\n'
              '    { static FILE *vt; static unsigned long ln = 0; if (hpos == 0u) { ln++; if (!vt && getenv("PROBE_VT")) vt = fopen(getenv("PROBE_VT"), "w");\n'
              '      if (vt && chipset->den_vprev != (uint8_t)vertical_open) fprintf(vt, "%lu %u %u\\n", ln, (unsigned)vpos, (unsigned)chipset->den_vprev); } }   /* nVT */\n'
              '\n    /*\n     * STEPS 1, 2 AND 3')
if '#include <stdio.h>' not in s: s = '#include <stdio.h>\n' + s
if '#include <stdlib.h>' not in s: s = '#include <stdlib.h>\n' + s
open(p, 'w').write(s)
EOF
            ;;
        noS) python3 -I - "$T/src/machine/am_chipset.c" <<'EOF' || exit 1
import sys, re
p = sys.argv[1]; s = open(p).read()
calls = re.findall(r'merged = den_sprites\(chipset, q, c, in_window,', s)
assert len(calls) == 1, len(calls)
s = s.replace('merged = den_sprites(chipset, q, c, in_window,', 'merged = den_sprites(chipset, q, p, in_window,')   # R-noS
open(p, 'w').write(s)
EOF
            ;;
        esac
        ( cd "$T" && nice -n 19 gcc -O2 -DNDEBUG "${DEF[@]}" -I include -I tools/refexport -I "$S/gen" -o refexport tools/refexport/refexport_main.c tools/refexport/refexport.c \
            src/machine/am_bus.c src/machine/am_chipset.c src/machine/am_cia.c src/machine/am_cpu.c src/machine/am_drive.c src/machine/am_kbd_model.c \
            src/machine/am_machine.c src/machine/am_memory.c src/machine/am_pointing_model.c src/machine/am_timing.c ) || { echo "  [FAIL] build $v"; exit 1; }
    fi
done
run() {   # run <variant|clean> <title>
    local v=$1 t=$2 R RB st extra=(); R="$S/runs/$v.$t"; mkdir -p "$R"
    st=-; [ -f "$ROOT/golden/$t/stages.txt" ] && st="$ROOT/golden/$t/stages.txt"
    if [ "$v" = clean ]; then
        RB="$B/refexport"; extra=(--title "$(sed -n 's/^title //p' "$ROOT/golden/$t/manifest.txt")" --commit "$C")
    else
        RB="$S/$v/refexport"; extra=(--rows "$R/rows")
    fi
    [ "$st" != - ] && extra+=(--stages "$st")
    PROBE_FH="$R/fh" PROBE_VT="$R/vt" nice -n 19 "$RB" --rom "$ROM" --adf "$(adf_of "$t")" --fields "$(fields_of "$t")" --out "$R/manifest" "${extra[@]}" > /dev/null 2> "$R/err.txt"
    echo $? > "$R/rc"
}
J=()
for t in state_of_the_art capricorn_one workbench_13 spooky; do J+=("B15 $t" "noS $t"); done
J+=("B30 state_of_the_art" "noV state_of_the_art" "nVT state_of_the_art")
for t in state_of_the_art capricorn_one workbench_13; do J+=("clean $t"); done
i=0
while [ $i -lt ${#J[@]} ]; do
    run ${J[$i]} &
    [ $((i + 1)) -lt ${#J[@]} ] && run ${J[$((i + 1))]} &
    wait; i=$((i + 2))
done
python3 -I "$HERE/goldens_r0580_check.py" "$ROOT" "$S/runs" "${R0580_G2OUT:-/home/francesco/aminds-build/r0580-g2r1/out}"; rc=$?
if [ "$rc" = 0 ] && [ "$WRITE" = "--write" ]; then
    cp "$S/runs/clean.state_of_the_art/manifest" "$ROOT/golden/state_of_the_art/manifest.txt"
    echo "  golden/state_of_the_art/manifest.txt written from the corrected Reference (commit $C)"
fi
[ "$rc" = 0 ] && echo "R0580 GOLDENS: PASS" || echo "R0580 GOLDENS: FAIL"
exit $rc
