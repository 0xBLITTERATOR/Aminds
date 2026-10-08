#!/usr/bin/env bash
# R0531 T-SWEEP (specs/lost_sector.md section 3): the 22-phase sweep, both machines, the loss census independent of any inside-test predicate.
#   run_sweep.sh <bin-dir> fixed|unfixed
# The two-makedir scratch disk (ss_min2.txt) at phases 0, 288, ..., 6048, 3,000 fields, census and census_ref.
#   fixed  : at every phase, per machine, 7 runs, generation 8, bad_sectors 0, 0 losses, 0 walker findings, 25 directories, bitmap and tree in
#            agreement, the two machines' media byte-identical;
#   unfixed: per machine, 154 runs, 18 losses, 14 of the 22 sessions losing at least one sector, four of them two (a census that reads 0 here
#            would not be measuring the defect, and fails).
# Without the ROM or the ADF: prints `T-SWEEP: SKIPPED (ADF absent)` and exits 0.
set -u
. "$(dirname "${BASH_SOURCE[0]}")/r0531_common.sh"
BIN="$(cd "$1" && pwd)"; MODE="$2"
have_inputs || { echo "T-SWEEP: SKIPPED (ADF absent)"; exit 0; }
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
H0=$(sha256sum "$WB" | cut -d' ' -f1)
min_disk ss_min2.txt "$W/min2.adf"
PH="0 288 576 864 1152 1440 1728 2016 2304 2592 2880 3168 3456 3744 4032 4320 4608 4896 5184 5472 5760 6048"
for m in census census_ref; do for p in $PH; do echo "$BIN/$m $ROM $W/min2.adf 3000 $W/$m.$p.adf $p > $W/$m.$p.log"; done; done | xargs -P 4 -I{} sh -c '{}'
tot_runs_n=0; tot_runs_r=0; tot_loss_n=0; tot_loss_r=0; sess_n=0; sess_r=0; two_n=0; two_r=0
for p in $PH; do
    for m in census census_ref; do
        runs=$(endf "$W/$m.$p.log" runs); loss=$(endf "$W/$m.$p.log" LOSSES); gen=$(endf "$W/$m.$p.log" gen); bsec=$(endf "$W/$m.$p.log" bad_sectors)
        if [ $m = census ]; then tot_runs_n=$((tot_runs_n+runs)); tot_loss_n=$((tot_loss_n+loss)); [ "$loss" -ge 1 ] && sess_n=$((sess_n+1)); [ "$loss" -ge 2 ] && two_n=$((two_n+1))
        else tot_runs_r=$((tot_runs_r+runs)); tot_loss_r=$((tot_loss_r+loss)); [ "$loss" -ge 1 ] && sess_r=$((sess_r+1)); [ "$loss" -ge 2 ] && two_r=$((two_r+1)); fi
        if [ "$MODE" = fixed ]; then
            w=$(adf walk "$W/$m.$p.adf")
            [ "$runs" = 7 ] && [ "$loss" = 0 ] && [ "$gen" = 8 ] && [ "$bsec" = 0 ] && [ "$w" = "dirs=25 errors=0 unref=0 bmx=0" ] \
              && ok "phase $p, $m: 7 runs, 0 losses, generation 8, bad_sectors 0, 0 walker findings, 25 directories" \
              || bad "phase $p, $m: runs $runs, losses $loss, generation $gen, bad_sectors $bsec, walker $w"
        fi
    done
    if [ "$MODE" = fixed ]; then cmp -s "$W/census.$p.adf" "$W/census_ref.$p.adf" && ok "phase $p: media byte-identical" || bad "phase $p: the two machines' media DIFFER"; fi
done
if [ "$MODE" = unfixed ]; then
    [ $tot_runs_n = 154 ] && [ $tot_loss_n = 18 ] && [ $sess_n = 14 ] && [ $two_n = 4 ] && ok "new machine, unfixed: 154 runs, 18 losses, 14 of 22 sessions losing at least one sector, four of them two" || bad "new machine: runs $tot_runs_n losses $tot_loss_n sessions $sess_n two-loss $two_n"
    [ $tot_runs_r = 154 ] && [ $tot_loss_r = 18 ] && [ $sess_r = 14 ] && [ $two_r = 4 ] && ok "Reference, unfixed: 154 runs, 18 losses, 14 of 22 sessions, four with two" || bad "Reference: runs $tot_runs_r losses $tot_loss_r sessions $sess_r two-loss $two_r"
else
    [ $tot_loss_n = 0 ] && [ $tot_loss_r = 0 ] && ok "the census reads 0 losses over $tot_runs_n + $tot_runs_r runs (22 phases, both machines)" || bad "the census reads $tot_loss_n / $tot_loss_r losses"
fi
[ "$(sha256sum "$WB" | cut -d' ' -f1)" = "$H0" ] && ok "the original Wb13_1.adf is unchanged" || bad "THE ORIGINAL Wb13_1.adf CHANGED"
if [ $fail = 0 ]; then echo "T-SWEEP ($MODE): PASS"; else echo "T-SWEEP ($MODE): FAIL"; fi
exit $fail
