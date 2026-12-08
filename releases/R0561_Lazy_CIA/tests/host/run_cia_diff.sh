#!/usr/bin/env bash
#
# run_cia_diff.sh - R0561 T2 (ADR-0022 Amendment A1 D8 T2, RATIFIED 2026-11-15; R0559's Q1 a carried: mandatory).
# Runs test_cia_lazy_diff built against the candidate machine and against the Frozen Reference (or, for the tests-first run, against
# the unchanged machine) on the three families, compares the two traces of each family with cmp, and prints the candidate's
# invariant and coverage lines. Exit 0 iff every family's traces are byte-identical and the candidate reports no violation.
# Usage: bash run_cia_diff.sh <candidate-bin> <reference-bin> <work-dir> [R_SEEDS R_CCK D_SEEDS D_CCK L_SEEDS L_CCK [S_SEEDS S_CCK]]
#   default sizes: R 400 x 400,000 (R0545's and Gate 0's size), D 100 x 200,000 (the dense family), L 16 x 600,000 (the long gap),
#   S 200 x 400,000 (the serial output mode with SP enabled: R0561's rebase onto R0565's ADR-0022 A2, 2026-12-07)
set -u
C="${1:?candidate binary}"; R="${2:?reference binary}"; W="${3:?work dir}"; mkdir -p "$W"
RS="${4:-400}"; RC="${5:-400000}"; DS="${6:-100}"; DC="${7:-200000}"; LS="${8:-16}"; LC="${9:-600000}"; SS="${10:-200}"; SC="${11:-400000}"
rc=0
for fam in R D L S; do
    case "$fam" in R) n="$RS"; k="$RC";; D) n="$DS"; k="$DC";; L) n="$LS"; k="$LC";; S) n="$SS"; k="$SC";; esac
    "$C" "$fam" 1 "$n" "$k" "$W/cand.$fam.trace" > "$W/cand.$fam.out" 2>&1 & p1=$!
    "$R" "$fam" 1 "$n" "$k" "$W/ref.$fam.trace" > "$W/ref.$fam.out" 2>&1 & p2=$!
    wait "$p1"; cr=$?; wait "$p2"; rr=$?
    echo "--- family $fam: $n seeds x $k colour clocks"
    sed 's/^/  candidate: /' "$W/cand.$fam.out"
    grep -E '^(tree|grand)' "$W/ref.$fam.out" | sed 's/^/  reference: /'
    if [ "$rr" -ne 0 ]; then echo "  [FAIL] the reference build exited $rr"; rc=1; fi
    if [ "$cr" -ne 0 ]; then echo "  [FAIL] the candidate build exited $cr"; rc=1; fi
    if cmp -s "$W/cand.$fam.trace" "$W/ref.$fam.trace"; then
        echo "  [PASS] family $fam: the two traces are byte-identical ($(stat -c %s "$W/cand.$fam.trace") bytes, $(grep -c . "$W/cand.$fam.trace") lines)"
    else
        echo "  [FAIL] family $fam: the traces differ: $(cmp "$W/cand.$fam.trace" "$W/ref.$fam.trace" 2>&1 | head -1); seeds differing: $(diff <(grep '^SEED' "$W/cand.$fam.trace") <(grep '^SEED' "$W/ref.$fam.trace") | grep -c '^<')"; rc=1
    fi
    rm -f "$W/cand.$fam.trace" "$W/ref.$fam.trace"
done
[ "$rc" -eq 0 ] && echo "R0561 T2: PASS" || echo "R0561 T2: FAIL"
exit "$rc"
