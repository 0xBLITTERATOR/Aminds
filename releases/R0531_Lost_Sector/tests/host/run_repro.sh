#!/usr/bin/env bash
# R0531 T-REPRO (specs/lost_sector.md section 3): the deterministic reproduction of the board's state, both machines.
#   run_repro.sh <bin-dir> before|after
# A scratch copy of Wb13_1.adf whose s/startup-sequence is docs/gate0_scratch/ss_min2.txt, the drive's `word` set before the boot to 2016,
# 2880 and 3456 (a scratch-only phase shift: the census's word0), 3,000 fields, on census (the new machine) and census_ref (the Reference).
#   before (CTL-UNFIXED): phases 2016 and 2880 - generation 7, blocks 880 885 1585 1586 changed, 4 walker findings; phase 3456 - generation 6,
#                         blocks 880 885 1586 changed (the two-loss case);
#   after  (the corrected trees): generation 8 and blocks 880 885 1584 1585 1586, 0 walker findings, 25 directories, at all three phases;
#   both: the two machines' media byte-identical. The original Wb13_1.adf is read in place and its sha256 re-checked at the end.
# Without the ROM or the ADF: prints `T-REPRO: SKIPPED (ADF absent)` and exits 0.
set -u
. "$(dirname "${BASH_SOURCE[0]}")/r0531_common.sh"
BIN="$(cd "$1" && pwd)"; MODE="$2"
have_inputs || { echo "T-REPRO: SKIPPED (ADF absent)"; exit 0; }
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
H0=$(sha256sum "$WB" | cut -d' ' -f1)
min_disk ss_min2.txt "$W/min2.adf"
for p in 2016 2880 3456; do
    "$BIN/census"     "$ROM" "$W/min2.adf" 3000 "$W/new_$p.adf" $p > "$W/new_$p.log" &
    "$BIN/census_ref" "$ROM" "$W/min2.adf" 3000 "$W/ref_$p.adf" $p > "$W/ref_$p.log" &
    wait
done
for p in 2016 2880 3456; do
    for m in new ref; do
        gen=$(endf "$W/${m}_$p.log" gen); blocks=$(adf diff "$W/min2.adf" "$W/${m}_$p.adf"); w=$(adf walk "$W/${m}_$p.adf")
        errs=$(echo "$w" | sed -n 's/.*errors=\([0-9]*\).*/\1/p'); dirs=$(echo "$w" | sed -n 's/dirs=\([0-9]*\).*/\1/p')
        if [ "$MODE" = after ]; then
            [ "$gen" = 8 ] && [ "$blocks" = "880 885 1584 1585 1586" ] && [ "$errs" = 0 ] && [ "$dirs" = 25 ] \
              && ok "after, phase $p, $m: generation 8, blocks 880 885 1584 1585 1586, 0 walker findings, 25 directories" \
              || bad "after, phase $p, $m: generation $gen, blocks [$blocks], walker: $w"
        else
            case $p in
                3456) [ "$gen" = 6 ] && [ "$blocks" = "880 885 1586" ] && [ "$errs" -gt 0 ] && ok "before, phase $p, $m: generation 6, blocks 880 885 1586 (two losses), walker findings $errs" || bad "before, phase $p, $m: generation $gen, blocks [$blocks], walker: $w" ;;
                *)    [ "$gen" = 7 ] && [ "$blocks" = "880 885 1585 1586" ] && [ "$errs" = 4 ] && ok "before, phase $p, $m: generation 7, blocks 880 885 1585 1586, 4 walker findings" || bad "before, phase $p, $m: generation $gen, blocks [$blocks], walker: $w" ;;
            esac
        fi
    done
    cmp -s "$W/new_$p.adf" "$W/ref_$p.adf" && ok "phase $p: the two machines' media are byte-identical" || bad "phase $p: the two machines' media DIFFER"
done
[ "$(sha256sum "$WB" | cut -d' ' -f1)" = "$H0" ] && ok "the original Wb13_1.adf is unchanged (sha256 ${H0:0:8}...)" || bad "THE ORIGINAL Wb13_1.adf CHANGED"
if [ $fail = 0 ]; then echo "T-REPRO ($MODE): PASS"; else echo "T-REPRO ($MODE): FAIL"; fi
exit $fail
