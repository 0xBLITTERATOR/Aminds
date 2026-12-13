#!/usr/bin/env bash
# R0586 Gate 3 - THE FAIL-FIRST RUN: the SAME test sources (test_prefetch_queue.c, test_pq_sweep.c) compiled with -DR0586_BASE and linked by hand
# against the libraries of a `git archive` of the BASE commit (0a8c220d, the merge of origin/main before any R0586 code), for both trees. Never built
# by CMake. Prints each run's report; with a candidate build directory as the fourth argument it also diffs the T-P11 dumps (base against candidate,
# machine tree). Exit 0 iff the builds and the runs worked (the tests are EXPECTED to report failures on the base).
# Usage: failfirst_base_r0586.sh <base-build-dir> <base-src-dir> <out-dir> [<candidate-build-dir>]
set -u
BB="$(cd "${1:?base build dir}" && pwd)"; BS="$(cd "${2:?base source dir}" && pwd)"; mkdir -p "${3:?out dir}"; O="$(cd "$3" && pwd)"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
for t in test_prefetch_queue test_pq_sweep; do
    gcc -std=gnu17 -O1 -DR0586_BASE -I "$BS/include" "$HERE/$t.c" "$BB/libaminds_machine.a" -lm -o "$O/ff_${t}_machine" || exit 2
    gcc -std=gnu17 -O1 -DR0586_BASE -DR0586_TREE_REFERENCE -I "$BS/reference/include" "$HERE/$t.c" "$BB/libaminds_reference.a" -lm -o "$O/ff_${t}_reference" || exit 2
done
for t in test_prefetch_queue test_pq_sweep; do
    "$O/ff_${t}_machine"; echo "exit $?"
    "$O/ff_${t}_reference"; echo "exit $?"
done
"$O/ff_test_pq_sweep_machine" --dump "$O/tp11_base_machine.txt" || exit 2
"$O/ff_test_pq_sweep_reference" --dump "$O/tp11_base_reference.txt" || exit 2
if [ $# -ge 4 ]; then
    CB="$(cd "$4" && pwd)"
    "$CB/test_pq_sweep" --dump "$O/tp11_cand_machine.txt" || exit 2
    "$CB/test_pq_sweep_ref" --dump "$O/tp11_cand_reference.txt" || exit 2
    for t in machine reference; do
        if cmp -s "$O/tp11_base_$t.txt" "$O/tp11_cand_$t.txt"; then
            echo "  [PASS] T-P11 ($t tree): the 65536-line dump of the corrected tree equals the base's byte for byte"
        else
            echo "  [FAIL] T-P11 ($t tree): the dumps differ"; diff "$O/tp11_base_$t.txt" "$O/tp11_cand_$t.txt" | head -20
        fi
    done
fi
exit 0
