#!/usr/bin/env bash
# R0585 Gate 3 - THE FAIL-FIRST RUN: the SAME test source (test_copper_skip_halt.c) linked by hand against the libraries of a `git archive` of the BASE commit
# (the merge of R0584's tip into r0585-gate0, before any R0585 code), for both trees. Never built by CMake. Prints each tree's report; exit 0 iff the build and the run
# worked (the test is EXPECTED to report failures there).
# Usage: failfirst_base_r0585.sh <base-build-dir> <base-src-dir> <out-dir>
set -u
BB="$(cd "${1:?base build dir}" && pwd)"; BS="$(cd "${2:?base source dir}" && pwd)"; mkdir -p "${3:?out dir}"; O="$(cd "$3" && pwd)"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
gcc -std=gnu17 -O1 -I "$BS/include" "$HERE/test_copper_skip_halt.c" "$BB/libaminds_machine.a" -lm -o "$O/ff_machine" || exit 2
gcc -std=gnu17 -O1 -DR0585_TREE_REFERENCE -I "$BS/reference/include" "$HERE/test_copper_skip_halt.c" "$BB/libaminds_reference.a" -lm -o "$O/ff_reference" || exit 2
"$O/ff_machine"; echo "exit $?"
"$O/ff_reference"; echo "exit $?"
exit 0
