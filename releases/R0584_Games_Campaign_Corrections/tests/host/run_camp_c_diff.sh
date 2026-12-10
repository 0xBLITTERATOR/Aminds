#!/usr/bin/env bash
# R0584 T-C5 (spec section C): the pointing model of the corrected Frozen Reference (aminds_reference_pad2) equals the machine's (aminds_tp_machine) by output.
# Runs the two executables of ONE source (test_camp_c_pad2, test_camp_c_pad2_ref), each writing its trace of 400 events, and cmp's the traces.
# Usage: run_camp_c_diff.sh <test_camp_c_pad2> <test_camp_c_pad2_ref>
set -u
A="${1:?machine-tree executable}"; B="${2:?reference-tree executable}"
T="$(mktemp -d "${TMPDIR:-/tmp}/r0584c.XXXXXX")" || exit 2
trap 'rm -f "$T/new.trace" "$T/ref.trace"; rmdir "$T"' EXIT
"$A" "$T/new.trace" > /dev/null || { echo "  [FAIL] the machine-tree executable failed"; exit 1; }
"$B" "$T/ref.trace" > /dev/null || { echo "  [FAIL] the reference-tree executable failed"; exit 1; }
n=$(wc -l < "$T/new.trace")
[ "$n" -eq 400 ] || { echo "  [FAIL] the trace has $n lines, want 400"; exit 1; }
if cmp -s "$T/new.trace" "$T/ref.trace"; then echo "  [PASS] T-C5: the two traces (400 events, $(wc -c < "$T/new.trace") bytes) are byte-identical"; exit 0; fi
echo "  [FAIL] T-C5: the traces differ; first difference:"; diff "$T/new.trace" "$T/ref.trace" | head -4; exit 1
