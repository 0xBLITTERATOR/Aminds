#!/usr/bin/env bash
# R0591 Gate 3 - THE FAIL-FIRST RUN: the SAME test source (test_custom_mirror.c) linked by hand against the libraries of a `git archive` of the BASE commit
# (e884ae3e: main before any R0591 code; its src equals 4503c451's), for both trees. Never built by CMake. Prints each tree's report; exit 0 iff the build and the run
# worked (the test is EXPECTED to report failures there).
# Usage: failfirst_base_r0591.sh <base-build-dir> <base-src-dir> <out-dir>
set -u
BB="$(cd "${1:?base build dir}" && pwd)"; BS="$(cd "${2:?base source dir}" && pwd)"; mkdir -p "${3:?out dir}"; O="$(cd "$3" && pwd)"
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
gcc -std=gnu17 -O1 -DR0591_BASE -I "$BS/include" "$HERE/test_custom_mirror.c" "$BB/libaminds_machine.a" -lm -o "$O/ff_machine" || exit 2
gcc -std=gnu17 -O1 -DR0591_BASE -DR0591_TREE_REFERENCE -I "$BS/reference/include" "$HERE/test_custom_mirror.c" "$BB/libaminds_reference.a" -lm -o "$O/ff_reference" || exit 2
"$O/ff_machine"; echo "exit $?"
"$O/ff_reference"; echo "exit $?"
exit 0
