#!/usr/bin/env bash
# R0531 T-MAKEDIR (specs/lost_sector.md section 3): the guest scenario - thirty makedirs.
#   run_makedir.sh <bin-dir> fixed|unfixed
# A scratch copy of Wb13_1.adf whose startup-sequence is docs/gate0_scratch/ss_min30.txt (thirty makedirs), 6,500 fields, both machines.
#   fixed  : 71 runs, 0 losses, generation 71, 30 new directories (the original's 23 plus 30 = 53), bitmap and tree in agreement, 0 walker findings, media identical;
#   unfixed: 71 runs, 11 losses, generation 60, hash slots outside the disk (walker findings).
# GATED on ~/Amiga_Floppy/Wb13_1.adf and the Kickstart ROM: absent, prints `T-MAKEDIR: SKIPPED (ADF absent)` and exits 0 (Gate 4's log must show it RAN).
# The original is only read: its sha256 is taken before and after; the scratch files are under a mktemp -d, deleted on exit.
set -u
. "$(dirname "${BASH_SOURCE[0]}")/r0531_common.sh"
BIN="$(cd "$1" && pwd)"; MODE="$2"
have_inputs || { echo "T-MAKEDIR: SKIPPED (ADF absent)"; exit 0; }
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
H0=$(sha256sum "$WB" | cut -d' ' -f1)
case "$H0" in $WB_SHA*) ok "the original Wb13_1.adf has the expected sha256 ($WB_SHA...)";; *) bad "the original Wb13_1.adf is not the expected image ($H0)";; esac
min_disk ss_min30.txt "$W/min30.adf"
"$BIN/census"     "$ROM" "$W/min30.adf" 6500 "$W/new.adf" 0 > "$W/new.log" &
"$BIN/census_ref" "$ROM" "$W/min30.adf" 6500 "$W/ref.adf" 0 > "$W/ref.log" &
wait
for m in new ref; do
    runs=$(endf "$W/$m.log" runs); loss=$(endf "$W/$m.log" LOSSES); gen=$(endf "$W/$m.log" gen); w=$(adf walk "$W/$m.adf")
    errs=$(echo "$w" | sed -n 's/.*errors=\([0-9]*\).*/\1/p'); dirs=$(echo "$w" | sed -n 's/dirs=\([0-9]*\).*/\1/p')
    if [ "$MODE" = fixed ]; then
        [ "$runs" = 71 ] && [ "$loss" = 0 ] && [ "$gen" = 71 ] && [ "$w" = "dirs=53 errors=0 unref=0 bmx=0" ] \
          && ok "$m: 71 runs, 0 losses, generation 71, 30 new directories (23 + 30 = 53), the bitmap and the tree in agreement" || bad "$m: runs $runs, losses $loss, generation $gen, walker $w"
    else
        [ "$runs" = 71 ] && [ "$loss" = 11 ] && [ "$gen" = 60 ] && [ "$errs" -gt 0 ] \
          && ok "$m, unfixed: 71 runs, 11 losses, generation 60, $errs walker findings" || bad "$m, unfixed: runs $runs, losses $loss, generation $gen, walker $w"
    fi
done
cmp -s "$W/new.adf" "$W/ref.adf" && ok "the two machines' media are byte-identical" || bad "the two machines' media DIFFER"
[ "$(sha256sum "$WB" | cut -d' ' -f1)" = "$H0" ] && ok "the original Wb13_1.adf is unchanged after the run" || bad "THE ORIGINAL Wb13_1.adf CHANGED"
if [ $fail = 0 ]; then echo "T-MAKEDIR ($MODE): PASS (ran)"; else echo "T-MAKEDIR ($MODE): FAIL"; fi
exit $fail
