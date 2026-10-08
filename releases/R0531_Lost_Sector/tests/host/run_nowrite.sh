#!/usr/bin/env bash
# R0531 T-NOWRITE (specs/lost_sector.md section 3): the goldens write no disk. The census harness (a watcher on `recording`, the medium's
# `generation` and its hash) over State of the Art (12,800 fields), Capricorn One (12,000) and Workbench 1.3 (6,000), on the corrected Reference
# and the corrected new machine: runs=0, generation 0, bad_sectors 0, and the diskette's sha256 after equals before.
#   run_nowrite.sh <bin-dir>
# The diskettes and the ROM are read IN PLACE; the dump of the medium goes to a mktemp -d. Without them: SKIPPED, exit 0.
set -u
. "$(dirname "${BASH_SOURCE[0]}")/r0531_common.sh"
BIN="$(cd "$1" && pwd)"
have_inputs && [ -f "$FLOPPY/State of the Art (Spaceballs).adf" ] && [ -f "$FLOPPY/Capricorn One (Cydonia).adf" ] || { echo "T-NOWRITE: SKIPPED (ADF absent)"; exit 0; }
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
declare -A ADF=( [soa]="$FLOPPY/State of the Art (Spaceballs).adf" [cap]="$FLOPPY/Capricorn One (Cydonia).adf" [wb]="$WB" )
declare -A N=( [soa]=12800 [cap]=12000 [wb]=6000 )
for t in soa cap wb; do
    "$BIN/census"     "$ROM" "${ADF[$t]}" ${N[$t]} "$W/$t.census.out"     0 > "$W/$t.census.log" &
    "$BIN/census_ref" "$ROM" "${ADF[$t]}" ${N[$t]} "$W/$t.census_ref.out" 0 > "$W/$t.census_ref.log" &
    wait
done
for t in soa cap wb; do for m in census census_ref; do
    runs=$(endf "$W/$t.$m.log" runs); gen=$(endf "$W/$t.$m.log" gen); bs=$(endf "$W/$t.$m.log" bad_sectors); rec=$(endf "$W/$t.$m.log" recording)
    a=$(sha256sum "${ADF[$t]}" | cut -d' ' -f1); b=$(sha256sum "$W/$t.$m.out" | cut -d' ' -f1)
    [ "$runs" = 0 ] && [ "$gen" = 0 ] && [ "$bs" = 0 ] && [ "$rec" = 0 ] && [ "$a" = "$b" ] \
      && ok "$t, $m: ${N[$t]} fields, runs=0, generation 0, bad_sectors 0, the diskette's sha256 after equals before (${a:0:8}...)" \
      || bad "$t, $m: runs=$runs generation=$gen bad_sectors=$bs recording=$rec sha-equal=$([ "$a" = "$b" ] && echo yes || echo NO)"
done; done
if [ $fail = 0 ]; then echo "T-NOWRITE: PASS"; else echo "T-NOWRITE: FAIL"; fi
exit $fail
