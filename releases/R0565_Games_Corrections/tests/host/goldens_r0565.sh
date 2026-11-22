#!/usr/bin/env bash
# R0565 (specs/goldens_plan.md sections 1-3; reference/README.md "The procedure", step 6) - REGENERATE AND COMPARE.
#   1. THE VARIANTS (goldens_plan.md section 2 (1), (2)), built in a scratch tree from this checkout, never committed:
#        noGC  the corrected Reference without G's and C's hunks: the named commit plus the seven earlier patches, then R0565's edit
#              script (edit_script/) without edits_c, edits_c_hdr and edits_g;
#        noG   the same without G's hunks (edits_g) only;
#        probe the corrected Reference itself;
#      each with the scratch instrument edit_script/instrument.py (a hook at the top of path_word_write logging every CPU word write to
#      $DFF02A with its value, the writer's pc and the opcode there; a line at every field close with the pc, LOF, LACE and the clock's
#      frame counter), and its own refexport (target refexport only). Exports of the three titles with --rows --frames --every 1500.
#   2. THE CLEAN EXPORTS: the corrected Reference of <build-dir> (refexport), each title's own --title, --stages (golden/<t>/stages.txt,
#      re-anchored by section 3) and length, --commit <commit>.
#   3. THE CHECKS: goldens_r0565_check.py (sections 2 and 3). Only if every check holds does --write replace golden/<t>/manifest.txt.
# At most two exports run at once (the session rule). The ROM and the ADFs are read in place.
# Usage: goldens_r0565.sh <build-dir> <scratch-dir> <commit> [--write]
set -u
B="$(cd "${1:?build dir}" && pwd)"; S="${2:?scratch dir}"; mkdir -p "$S"; S="$(cd "$S" && pwd)"; C="${3:?commit}"; WRITE="${4:-}"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom
F=/home/francesco/Amiga_Floppy
ES="$HERE/edit_script"
export TMPDIR="${TMPDIR:-/home/francesco/aminds-build/tmp}"
adf_of() { case "$1" in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; esac; }
NAMED=$(sed -n 's/^\*\*Named commit: `\([0-9a-f]*\)`.*/\1/p' "$ROOT/reference/README.md" | head -1)
PREV=$(ls "$ROOT"/reference/corrections/*.patch | LC_ALL=C sort | grep -v R0565_)
mkdir -p "$S/runs"
for v in noGC noG probe; do
    T="$S/$v/src"
    if [ ! -x "$S/$v/build/refexport" ]; then
        mkdir -p "$T" && tar -C "$ROOT" --exclude=./.git --exclude='./build*' -cf - . | tar -x -C "$T"
        if [ "$v" != probe ]; then
            mkdir -p "$S/$v/base" && git -C "$ROOT" archive "$NAMED" src/machine include/aminds | tar -x -C "$S/$v/base"
            ( cd "$S/$v/base" && for p in $PREV; do git apply "$p" || exit 1; done ) || { echo "  [FAIL] the seven patches do not apply"; exit 1; }
            cp "$S/$v/base/src/machine/"* "$T/reference/src/machine/"; cp "$S/$v/base/include/aminds/"* "$T/reference/include/aminds/"
            for e in edits_a edits_b edits_d edits_ef edits_ef2 edits_f_machine; do python3 -I "$ES/$e.py" "$T/reference" > /dev/null || exit 1; done
            [ "$v" = noG ] && { python3 -I "$ES/edits_c.py" "$T/reference" > /dev/null; python3 -I "$ES/edits_c_hdr.py" "$T/reference" > /dev/null; }
            python3 -I "$ES/edits_misc.py" "$T/reference" > /dev/null || exit 1
        fi
        python3 -I "$ES/instrument.py" "$T" || exit 1
        cmake -S "$T" -B "$S/$v/build" -DCMAKE_BUILD_TYPE=Release > "$S/$v/cfg.log" 2>&1 && nice -n 19 cmake --build "$S/$v/build" -j2 --target refexport > "$S/$v/build.log" 2>&1 \
            || { echo "  [FAIL] build $v"; exit 1; }
    fi
done
run() {   # run <variant|clean> <title>
    local v=$1 t=$2 RB R; R="$S/runs/$v.$t"; mkdir -p "$R/frames"
    [ "$v" = clean ] && RB="$B/refexport" || RB="$S/$v/build/refexport"
    local title n extra=(); title=$(sed -n 's/^title //p' "$ROOT/golden/$t/manifest.txt"); n=$(sed -n 's/^fields //p' "$ROOT/golden/$t/manifest.txt")
    [ "$v" != clean ] && extra=(--rows "$R/rows" --frames "$R/frames" --every 1500)
    # the variants read the stages golden/ was exported with (the code commit's, before section 3's re-anchoring), so that (1a) compares
    # S lines at the same anchors; the clean export reads the re-anchored stages.txt that goes into golden/ (Gate 3 recipe fix: the first
    # run of this script gave every variant the new anchors and (1a) failed on the S lines alone)
    local st="$ROOT/golden/$t/stages.txt"
    if [ "$v" != clean ]; then git -C "$ROOT" show "$C:golden/$t/stages.txt" > "$S/stages_old.$t.txt" && st="$S/stages_old.$t.txt"; fi
    R0565_LOG="$R/probe.log" nice -n 19 "$RB" --rom "$ROM" --adf "$(adf_of "$t")" --fields "$n" --stages "$st" --title "$title" \
        --commit "$C" --out "$R/manifest" "${extra[@]}" > /dev/null 2> "$R/err.txt"; echo $? > "$R/rc"
}
for t in workbench_13 capricorn_one state_of_the_art; do
    run noGC "$t" & run noG "$t" & wait
    run probe "$t" & run clean "$t" & wait
done
python3 -I "$HERE/goldens_r0565_check.py" "$ROOT" "$S/runs"; rc=$?
if [ "$rc" = 0 ] && [ "$WRITE" = "--write" ]; then
    for t in workbench_13 capricorn_one state_of_the_art; do cp "$S/runs/clean.$t/manifest" "$ROOT/golden/$t/manifest.txt"; done
    echo "  golden/*/manifest.txt written from the corrected Reference (commit $C)"
fi
[ "$rc" = 0 ] && echo "R0565 GOLDENS: PASS" || echo "R0565 GOLDENS: FAIL"
exit $rc
