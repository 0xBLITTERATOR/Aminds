#!/usr/bin/env bash
# run_clean_timed.sh - R0582 Gate 3 (ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; L1; specs/clean_core2.md revision 3,
# CC-15.5 T-TIMED). Model in force: Opus 5.5. clean_timed_model.py is docs/gate1/clean_timed_model_r3.py.txt INSTALLED (a byte-identical copy: the first check);
# its output must reproduce docs/gate1/clean_timed_model_out_r3.txt to the figure: (1) the main run (the note, tables K, K3, K2) equals the record's lines up to
# its "== REGRESSION" block; (2) the --regress run against R0546's ORIGINAL flip_cells_timed.py (C = 0: R0546's run to the figure, four configurations) prints
# SAME on each and "(regression bad: 0)", and its four result lines equal the record's. The record's regression HEADER says "(revision 3)" where the installed
# model prints "(revision 2)" (Gate 1 edited the printed record's header line by hand; the code was not changed): the header line is not compared, the
# finding is in docs/gate3/gate3_implementation_notes.txt (F-G3-7). Lines after the regression block (the run note, K3b) are Gate 1's hand-written notes.
# About three minutes on one core. Usage: bash run_clean_timed.sh [out-dir]   exit 0 iff every check passes. Not in `verify` (R0546's T-TIMED precedent).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"; REL="$(cd "${HERE}/../.." && pwd)"
O="${1:-${ROOT}/build-r0582-timed}"; mkdir -p "${O}" || exit 2; O="$(cd "${O}" && pwd)"
REC="${REL}/docs/gate1/clean_timed_model_out_r3.txt"
FAIL=0
pass() { echo "  [PASS] $*"; }
fail() { echo "  [FAIL] $*"; FAIL=1; }
echo "=== R0582 run_clean_timed.sh: T-TIMED (the timed model of the clean on core 2) ==="
cmp -s "${HERE}/clean_timed_model.py" "${REL}/docs/gate1/clean_timed_model_r3.py.txt" && pass "clean_timed_model.py is clean_timed_model_r3.py.txt byte for byte (installed, CC-15.5)" \
    || fail "clean_timed_model.py differs from docs/gate1/clean_timed_model_r3.py.txt"
python3 -I -B "${HERE}/clean_timed_model.py" > "${O}/main.out" 2>&1 || fail "the model's main run exited non-zero"
n=$(grep -n '^== REGRESSION' "${REC}" | head -1 | cut -d: -f1)
head -n $((n - 1)) "${REC}" | sed '${/^$/d}' > "${O}/record_main.txt"   # the record's blank line before its regression block is not the model's
if cmp -s "${O}/main.out" "${O}/record_main.txt"; then pass "the main run equals the record's $(wc -l < "${O}/record_main.txt") lines (the note, K, K3, K2) to the figure"
else fail "the main run differs from the record: $(diff "${O}/main.out" "${O}/record_main.txt" | head -4 | tr '\n' ' ')"; fi
R0546_TIMED="${ROOT}/releases/R0546_Flip_Core/tests/host/flip_cells_timed.py" python3 -I -B "${HERE}/clean_timed_model.py" --regress > "${O}/regress.out" 2>&1 || fail "--regress exited non-zero"
sed -n "$((n + 1)),$((n + 5))p" "${REC}" > "${O}/record_regress.txt"
tail -n +2 "${O}/regress.out" > "${O}/regress_body.txt"
if cmp -s "${O}/regress_body.txt" "${O}/record_regress.txt" && [ "$(grep -c ': SAME$' "${O}/regress.out")" = 4 ] && grep -q '(regression bad: 0)' "${O}/regress.out"; then
    pass "--regress: C = 0 equals R0546's flip_cells_timed.run on the four configurations (SAME x 4, bad 0), as recorded"
else fail "--regress: $(tr '\n' ' ' < "${O}/regress.out" | cut -c1-300)"; fi
echo "=== $([ "${FAIL}" -eq 0 ] && echo 'T-TIMED PASS' || echo 'T-TIMED FAILED') (outputs in ${O}) ==="
exit "${FAIL}"
