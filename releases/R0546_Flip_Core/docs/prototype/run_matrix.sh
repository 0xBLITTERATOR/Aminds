#!/usr/bin/env bash
# P1 matrix: exhaustive (2 fields, 2 vsyncs) and random (8, 8) over {NBUF, HOLD_VS, LATCHED} and the mutants.  usage: run_matrix.sh <outdir>
set -u
cd "$(dirname "$0")"; O=${1:-out}; mkdir -p "$O"; rm -f "$O"/*.out
runcfg() { tag=$1; n=$2; hv=$3; la=$4; F=$5; V=$6; runs=$7; shift 7
  gcc -O2 -DNBUF=$n -DHOLD_VS=$hv -DLATCHED=$la -DFIELDS=$F -DVSYNCS=$V "$@" -o "$O/x_$tag" p1_explore.c || exit 1
  "$O/x_$tag" "$runs" 7 > "$O/$tag.out" 2>&1; rm -f "$O/x_$tag"; }
for cfg in "n4h1la 4 1 1" "n4h1im 4 1 0" "n3h0im 3 0 0" "n4h0la 4 0 1" "n3h0la 3 0 1" "n3h1la 3 1 1" "n4h0im 4 0 0"; do
  set -- $cfg
  ( runcfg "e_$1" $2 $3 $4 2 2 0 ) &
  ( runcfg "r_$1" $2 $3 $4 8 8 5000000 ) &
  wait
done
# mutants on the intended configuration N=4, hold=1, latched
for m in MUT_SPLIT_WORD MUT_NO_UNCONSUMED MUT_BUSY_LATE MUT_REL_ALL; do
  ( runcfg "m_$m" 4 1 1 8 8 5000000 -D$m ) &
done
wait
for f in "$O"/*.out; do echo "--- $(basename $f)"; cat "$f"; done
