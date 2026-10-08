#!/usr/bin/env bash
# R0531: build the dual-tree instruments from the sources of a tree OTHER than the repository - a scratch copy holding the control
# (CTL-UNFIXED, `git archive e8325fe2`) or a mutant (specs/lost_sector.md section 4) - or from the repository itself. The flags are the
# libraries' own (build-*/CMakeFiles/aminds_machine.dir/flags.make: -O3 -DNDEBUG -std=c17 -Wall -Wextra -Werror; the Reference adds
# -Wframe-larger-than=4500000). The tests themselves are ALWAYS the repository's; only src/, include/ and reference/ come from <tree-root>.
#   build_variant.sh <tree-root> <out-dir>
# binaries in <out-dir>: pred pred_ref (T-PRED), run run_ref (T-RUN), census census_ref (the loss census of specs section 3,
# docs/gate2_scratch/census.c: it never calls or replicates span_inside_run).
set -eu
TREE="$(cd "$1" && pwd)"; OUT="$2"; mkdir -p "$OUT"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../../../.." && pwd)"
CF="-O3 -DNDEBUG -std=c17 -Wall -Wextra -Werror"
CFR="$CF -Wframe-larger-than=4500000"
ANALYSIS="$REPO/releases/R0462_Drive_And_Medium/docs/analysis"   # mfm_sector_vectors.h, included by the R0462 harness
build_lib() {   # <src-dir> <inc-dir> <tag> <flags>
    local f
    for f in "$1"/*.c; do echo "$f"; done | xargs -P 4 -I{} sh -c "gcc $4 -I'$2' -c '{}' -o '$OUT/$3_'\$(basename {} .c).o"
}
build_lib "$TREE/src/machine" "$TREE/include" new "$CF"
build_lib "$TREE/reference/src/machine" "$TREE/reference/include" ref "$CFR"
T="$HERE"
gcc $CF -I"$TREE/include" -DR0531_DRIVE_C="\"$TREE/src/machine/am_drive.c\"" "$T/test_pred.c" -o "$OUT/pred"
gcc $CF -I"$TREE/reference/include" -DR0531_DRIVE_C="\"$TREE/reference/src/machine/am_drive.c\"" "$T/test_pred.c" -o "$OUT/pred_ref"
gcc $CF -I"$TREE/include" -I"$ANALYSIS" "$T/test_run.c" "$OUT"/new_*.o -lm -o "$OUT/run"
gcc $CF -DR0531_TREE_REFERENCE -I"$TREE/reference/include" -I"$ANALYSIS" "$T/test_run.c" "$OUT"/ref_*.o -lm -o "$OUT/run_ref"
gcc -O2 -I"$TREE/include" "$REPO/releases/R0531_Lost_Sector/docs/gate2_scratch/census.c" "$OUT"/new_*.o -lm -o "$OUT/census"
gcc -O2 -I"$TREE/reference/include" "$REPO/releases/R0531_Lost_Sector/docs/gate2_scratch/census.c" "$OUT"/ref_*.o -lm -o "$OUT/census_ref"
echo "built: $(ls "$OUT" | grep -v '\.o$' | tr '\n' ' ')"
