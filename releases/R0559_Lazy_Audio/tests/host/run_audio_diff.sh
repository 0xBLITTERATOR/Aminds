#!/usr/bin/env bash
#
# run_audio_diff.sh - R0559 T2 (ADR-0041 Amendment A1 D8 T2, RATIFIED 2026-11-16; Q1 a: mandatory for Gate 4).
# Runs test_audio_lazy_diff built against the candidate machine and against the Frozen Reference (or, for the tests-first run,
# against the unchanged machine) on both families, compares the two traces of each family with cmp, and prints the candidate's
# invariant and coverage lines. Exit 0 iff both families' traces are byte-identical and the candidate reports no violation (and,
# for family L, its coverage target holds).
# Usage: bash run_audio_diff.sh <candidate-bin> <reference-bin> <work-dir> [R_SEEDS R_CCK L_SEEDS L_CCK]
#   default sizes: 400 x 400,000 (family R, R0545's CIA-test size) and 16 x 600,000 (family L)
set -u
C="${1:?candidate binary}"; R="${2:?reference binary}"; W="${3:?work dir}"; mkdir -p "$W"
RS="${4:-400}"; RC="${5:-400000}"; LS="${6:-16}"; LC="${7:-600000}"
rc=0
for fam in R L; do
    if [ "$fam" = R ]; then n="$RS"; k="$RC"; else n="$LS"; k="$LC"; fi
    "$C" "$fam" 1 "$n" "$k" "$W/cand.$fam.trace" > "$W/cand.$fam.out" 2>&1; cr=$?
    "$R" "$fam" 1 "$n" "$k" "$W/ref.$fam.trace" > "$W/ref.$fam.out" 2>&1; rr=$?
    echo "--- family $fam: $n seeds x $k colour clocks"
    sed 's/^/  candidate: /' "$W/cand.$fam.out"
    grep -E '^(tree|grand)' "$W/ref.$fam.out" | sed 's/^/  reference: /'
    if [ "$rr" -ne 0 ]; then echo "  [FAIL] the reference build exited $rr"; rc=1; fi
    if [ "$cr" -ne 0 ]; then echo "  [FAIL] the candidate build exited $cr"; rc=1; fi
    if cmp -s "$W/cand.$fam.trace" "$W/ref.$fam.trace"; then
        echo "  [PASS] family $fam: the two traces are byte-identical ($(stat -c %s "$W/cand.$fam.trace") bytes, $(grep -c . "$W/cand.$fam.trace") lines)"
    else
        echo "  [FAIL] family $fam: the traces differ: $(cmp "$W/cand.$fam.trace" "$W/ref.$fam.trace" 2>&1 | head -1)"; rc=1
    fi
    rm -f "$W/cand.$fam.trace" "$W/ref.$fam.trace"
done
[ "$rc" -eq 0 ] && echo "R0559 T2: PASS" || echo "R0559 T2: FAIL"
exit "$rc"
