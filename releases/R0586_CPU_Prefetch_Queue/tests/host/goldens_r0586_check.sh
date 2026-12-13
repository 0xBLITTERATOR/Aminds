#!/usr/bin/env bash
# R0586 - THE GOLDENS ARE UNCHANGED (specs/goldens_plan.md section 2, items 1-3; R0585's goldens_r0585_check.sh, re-titled): the corrected Reference (refexport of <build-dir>) exports the three
# acceptance titles with golden/<t>/stages.txt and their own length; every F line, the S lines and END must equal golden/<t>/manifest.txt
# line for line. The twelfth correction is predicted to change no acceptance picture or sample (goldens_plan section 1, a prediction); this script is the
# measurement, and it WRITES nothing. A differing line STOPS the Gate (goldens_plan section 3).
# Usage: [R0586_BASE=<dir>] goldens_r0586_check.sh <build-dir> <work-dir>      exit 0 iff all three equal
set -u
B="$(cd "${1:?build dir}" && pwd)"; W="${2:?work dir}"; mkdir -p "$W"; W="$(cd "$W" && pwd)"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "$HERE/../../../.." && pwd)"
ROM=/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom; F=/home/francesco/Amiga_Floppy
export TMPDIR="${TMPDIR:-/home/francesco/aminds-build/tmp}"
adf_of() { case "$1" in state_of_the_art) echo "$F/State of the Art (Spaceballs).adf";; capricorn_one) echo "$F/Capricorn One (Cydonia).adf";; workbench_13) echo "$F/Wb13_1.adf";; esac; }
rc=0
cd "$ROOT" || exit 2
for t in workbench_13 capricorn_one state_of_the_art; do
    title=$(sed -n 's/^title //p' golden/$t/manifest.txt); n=$(sed -n 's/^fields //p' golden/$t/manifest.txt)
    nice -n 19 "$B/refexport" --rom "$ROM" --adf "$(adf_of "$t")" --fields "$n" --stages "golden/$t/stages.txt" --title "$title" --commit scratch \
        --out "$W/$t.manifest" > /dev/null 2> "$W/$t.err" || { echo "  [FAIL] $t: refexport exited $?"; rc=1; continue; }
    nd=$(diff <(grep -E '^(F|S|END) ' "$W/$t.manifest") <(grep -E '^(F|S|END) ' "golden/$t/manifest.txt") | grep -c '^[<>]')
    nf=$(grep -c '^F ' "$W/$t.manifest")
    if [ "$nd" = 0 ] && [ "$nf" = "$n" ]; then echo "  [PASS] $t: $nf F lines, the S lines and END equal golden/$t/manifest.txt"
    else echo "  [FAIL] $t: $nd differing line(s) (F lines $nf of $n)"; rc=1; fi
done
# (2) the machine, serial (refexport_new) and the cores schedule (refexport_cores, when built): the same F lines as golden/<t>/manifest.txt; (3) the machine of the BASE the release builds on
# (R0586_BASE=<dir holding the base's refexport_new>, a `git archive` of the merge 0a8c220d): the same, so the corrected machine and the unmodified machine are F-line identical.
for x in refexport_new refexport_cores; do
    [ -x "$B/$x" ] || { echo "  [SKIP] $x is not built in $B"; continue; }
    for t in workbench_13 capricorn_one state_of_the_art; do
        title=$(sed -n 's/^title //p' golden/$t/manifest.txt); n=$(sed -n 's/^fields //p' golden/$t/manifest.txt)
        nice -n 19 "$B/$x" --rom "$ROM" --adf "$(adf_of "$t")" --fields "$n" --stages "golden/$t/stages.txt" --title "$title" --commit scratch \
            --out "$W/$x.$t.manifest" > /dev/null 2> "$W/$x.$t.err" || { echo "  [FAIL] $x $t: exited $?"; rc=1; continue; }
        nd=$(diff <(grep -E '^(F|S|END) ' "$W/$x.$t.manifest") <(grep -E '^(F|S|END) ' "golden/$t/manifest.txt") | grep -c '^[<>]')
        [ "$nd" = 0 ] && echo "  [PASS] $x $t: F, S and END lines equal golden/$t/manifest.txt" || { echo "  [FAIL] $x $t: $nd differing line(s)"; rc=1; }
    done
done
if [ -n "${R0586_BASE:-}" ] && [ -x "$R0586_BASE/refexport_new" ]; then
    for t in workbench_13 capricorn_one state_of_the_art; do
        title=$(sed -n 's/^title //p' golden/$t/manifest.txt); n=$(sed -n 's/^fields //p' golden/$t/manifest.txt)
        nice -n 19 "$R0586_BASE/refexport_new" --rom "$ROM" --adf "$(adf_of "$t")" --fields "$n" --stages "golden/$t/stages.txt" --title "$title" --commit scratch \
            --out "$W/base.$t.manifest" > /dev/null 2> "$W/base.$t.err" || { echo "  [FAIL] base $t: exited $?"; rc=1; continue; }
        nd=$(diff <(grep '^F ' "$W/base.$t.manifest") <(grep '^F ' "$W/refexport_new.$t.manifest") | grep -c '^[<>]')
        [ "$nd" = 0 ] && echo "  [PASS] base machine $t: the unmodified machine's F lines equal the corrected machine's" || { echo "  [FAIL] base machine $t: $nd differing line(s)"; rc=1; }
    done
else echo "  [SKIP] R0586_BASE is not set: the unmodified machine is not compared"; fi
[ "$rc" = 0 ] && echo "R0586 GOLDENS UNCHANGED: PASS" || echo "R0586 GOLDENS UNCHANGED: FAIL"
exit $rc
