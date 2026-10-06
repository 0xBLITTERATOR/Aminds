#!/usr/bin/env bash
# R0530: build the three dual-tree suites (T-LEVEL, T-CHAIN, T-COP, each in its new-machine and corrected-Reference form) from the sources
# of a tree OTHER than the repository - a scratch copy with a control patch or a mutant applied (spec sections 3.1 L12 and 3.7). The flags are
# the library's own (build-*/CMakeFiles/aminds_machine.dir/flags.make: -O3 -DNDEBUG -std=c17 -Wall -Wextra -Werror).
#   build_variant.sh <tree-root> <out-dir>     binaries: <out>/{level,chain,copper}{,_ref} and <out>/interrupts
# The tests themselves are always the repository's; only src/, include/ and reference/ come from <tree-root>.
set -eu
TREE="$(cd "$1" && pwd)"; OUT="$2"; mkdir -p "$OUT"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(cd "$HERE/../../../.." && pwd)"
ANALYSIS="$REPO/releases/R0462_Drive_And_Medium/docs/analysis"
CF="-O3 -DNDEBUG -std=c17 -Wall -Wextra -Werror"
build_lib() {   # <src-dir> <inc-dir> <tag>
    local f
    for f in "$1"/*.c; do
        echo "$f"
    done | xargs -P 4 -I{} sh -c 'gcc '"$CF"' -I"'"$2"'" -c "{}" -o "'"$OUT"'/'"$3"'_$(basename {} .c).o"'
}
build_lib "$TREE/src/machine" "$TREE/include" new
build_lib "$TREE/reference/src/machine" "$TREE/reference/include" ref
for t in level chain copper; do
    gcc $CF -I"$TREE/include" -I"$ANALYSIS" "$HERE/test_irq_$t.c" "$OUT"/new_*.o -lm -o "$OUT/$t"
    gcc $CF -DR0530_TREE_REFERENCE -I"$TREE/reference/include" -I"$ANALYSIS" "$HERE/test_irq_$t.c" "$OUT"/ref_*.o -lm -o "$OUT/${t}_ref"
done
# the frozen suite whose order-A assertions A1.D6 amends, against the new machine's objects
gcc $CF -I"$TREE/include" "$REPO/tests/machine/test_machine_interrupts.c" "$OUT"/new_*.o -lm -o "$OUT/interrupts"
echo "built: $(ls "$OUT" | grep -v '\.o$' | tr '\n' ' ')"
