#!/usr/bin/env bash
# R0534 (specs/substrate_probe.md 6.3) - build and run the unit test T1-T12: once as the default build, once per skip token (T3), once with
# all eight, and the capture-grammar check over the default build's output.
#
# Usage: bash run_unit_tests.sh [repo-root] [probe-source-dir]
#   probe-source-dir   a directory holding the substrate_probe.c to test (default: <repo>/src/hal/rpi4); the mutation runner points it at a
#                      scratch copy.  uart0.h and substrate_probe.h are taken from the same directory.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${1:-${HERE}/../../../..}" && pwd)"
SRC="${2:-${ROOT}/src/hal/rpi4}"
W="$(mktemp -d "${TMPDIR:-/tmp}/r0534_unit.XXXXXX")"
trap 'rm -rf "${W}"' EXIT
CC=${CC:-cc}
NAME='"r0534-unit"'
CFG='"layout=default kickstart=no music=on stages=off disk=Wb13_1.adf substrate-probe=on"'
FLAGS=(-std=gnu17 -Wall -Wextra -Werror -O1 -DSP_HOST_SEAM "-DAMINDS_IMAGE_NAME=${NAME}" "-DAMINDS_IMAGE_CONFIG=${CFG}" "-I${SRC}" "-I${HERE}")
FAIL=0
echo "=== R0534 host unit test T1-T12 (substrate_probe.c: ${SRC}/substrate_probe.c) ==="
python3 -I "${HERE}/gen_golden.py" "${W}/golden" || exit 2
# the committed goldens must be what the generator writes (they are reviewed text)
for f in "${W}"/golden/*; do
    cmp -s "$f" "${HERE}/$(basename "$f")" || { echo "  [FAIL] ${HERE}/$(basename "$f") differs from gen_golden.py's output"; FAIL=1; }
done
python3 -I "${HERE}/fnv_check.py" windows > "${W}/digests.txt" || exit 2
PASSED=1
build_run() {   # build_run <label> <extra cc flags...>
    local label="$1"; shift
    $CC "${FLAGS[@]}" "$@" -o "${W}/t_${label}" "${HERE}/test_substrate_probe.c" 2> "${W}/cc_${label}.log" || { echo "  [FAIL] ${label}: does not compile"; head -5 "${W}/cc_${label}.log"; FAIL=1; PASSED=0; return; }
    "${W}/t_${label}" "${HERE}" "${W}/digests.txt" "${W}/actual_${label}.out" || { echo "  [FAIL] ${label}"; FAIL=1; PASSED=0; return; }
}
PASSED=1; build_run default; [ "${PASSED}" -eq 1 ] && echo "  [PASS] T1, T2, T4-T12 (default build)"
for t in cpuectlr cpuactlr l2ctlr cbar gicd gicc cptr cpacr; do
    T=$(echo "$t" | tr a-z A-Z)
    build_run "skip_${t}" "-DAM_SP_SKIP_${T}=1" "-DSP_T3_TOKEN=\"${t}\""
done
build_run skip_all -DAM_SP_SKIP_CPUECTLR=1 -DAM_SP_SKIP_CPUACTLR=1 -DAM_SP_SKIP_L2CTLR=1 -DAM_SP_SKIP_CBAR=1 -DAM_SP_SKIP_GICD=1 -DAM_SP_SKIP_GICC=1 -DAM_SP_SKIP_CPTR=1 -DAM_SP_SKIP_CPACR=1 -DSP_T3_ALL=1
# the capture-grammar check (A9) over what the default build printed
if [ -f "${W}/actual_default.out" ]; then
    bash "${HERE}/check_log_grammar.sh" "${W}/actual_default.out" > "${W}/grammar.log" 2>&1 \
        && echo "  [PASS] check_log_grammar.sh on the unit test's output" \
        || { echo "  [FAIL] check_log_grammar.sh on the unit test's output"; sed 's/^/    /' "${W}/grammar.log" | head -8; FAIL=1; }
fi
[ -n "${SP_KEEP_OUTPUT:-}" ] && cp "${W}/actual_default.out" "${SP_KEEP_OUTPUT}" 2>/dev/null
[ "${FAIL}" -eq 0 ] && echo "UNIT TESTS PASS (default + 8 skip builds + all-skipped)" || echo "UNIT TESTS FAILED"
exit "${FAIL}"
