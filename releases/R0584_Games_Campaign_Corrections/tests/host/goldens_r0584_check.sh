#!/usr/bin/env bash
# R0584 - THE GOLDENS ARE UNCHANGED (Gate 2 / specs section "goldens"): the corrected Reference (refexport of <build-dir>) exports the three
# acceptance titles with golden/<t>/stages.txt and their own length; every F line, the S lines and END must equal golden/<t>/manifest.txt
# line for line. The tenth correction changes no acceptance picture or sample; this script is the proof, and it WRITES nothing.
# Usage: goldens_r0584_check.sh <build-dir> <work-dir>      exit 0 iff all three equal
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
[ "$rc" = 0 ] && echo "R0584 GOLDENS UNCHANGED: PASS" || echo "R0584 GOLDENS UNCHANGED: FAIL"
exit $rc
