#!/usr/bin/env bash
# R0539 (specs/smp_flip.md 4.3, F-U1 .. F-U6; ADR-0078 D4, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo") - build and run test_flip.c twice
# (compact: a default image; -DSMP_LONG_LINES: the research images' form), each under `timeout 20`, then F-U5: the captures the test wrote
# must pass check_flip_grammar.sh, and deliberately malformed ones must fail it (the eight unit mutants of the grammar, spec 3.3).
#
# Usage: bash run_unit_tests.sh [repo-root] [smp-source-dir]
#   smp-source-dir   a directory holding the smp_rpi4.c to test (default: <repo>/src/hal/rpi4); the mutation runner points it at a scratch copy.
#                    uart0.h, smp_layout.h and smp_rpi4.h are taken from the same directory.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${1:-${HERE}/../../../..}" && pwd)"
SRC="${2:-${ROOT}/src/hal/rpi4}"
R35="${ROOT}/releases/R0535_Secondary_Release/tests/host"
GRAM="${HERE}/check_flip_grammar.sh"
W="$(mktemp -d "${TMPDIR:-/tmp}/r0539_unit.XXXXXX")"
trap 'rm -rf "${W}"' EXIT
CC=${CC:-cc}
FAIL=0
echo "=== R0539 host unit test F-U1..F-U6 (smp_rpi4.c: ${SRC}/smp_rpi4.c) ==="
mkdir -p "${W}/cap_c" "${W}/cap_l"
build_run() {   # build_run <label> <capdir> <extra cc flags...>
    local label="$1" cap="$2"; shift 2
    if ! $CC -std=gnu17 -Wall -Wextra -Werror -O1 -DSMP_HOST_SEAM "$@" "-I${SRC}" "-I${R35}" "-I${HERE}" -o "${W}/t_${label}" "${HERE}/test_flip.c" 2> "${W}/cc_${label}.log"; then
        echo "  [FAIL] test_flip.c (${label}) does not compile"; head -8 "${W}/cc_${label}.log"; FAIL=1; return 1
    fi
    timeout 20 "${W}/t_${label}" "${R35}" "${cap}" > "${W}/out_${label}.log" 2>&1
    local rc=$?
    cat "${W}/out_${label}.log"
    if [ "${rc}" -eq 0 ]; then echo "  [PASS] ${label}: the checks pass"
    elif [ "${rc}" -eq 124 ]; then echo "  [FAIL] ${label}: the unit test did not finish in 20 s (an unbounded wait)"; FAIL=1
    else echo "  [FAIL] ${label}: the unit test failed (rc ${rc})"; FAIL=1; fi
}
build_run compact "${W}/cap_c"
build_run long "${W}/cap_l" -DSMP_LONG_LINES -DFLIP_LONG
# F-U5: the output of every case passes the flip's grammar checker (as a default boot; the long form's capture as a research boot)
for f in "${W}"/cap_c/*.log "${W}"/cap_l/*.log; do
    [ -f "${f}" ] || continue
    if bash "${GRAM}" "${f}" > "${W}/g.log" 2>&1; then echo "  [PASS] F-U5: check_flip_grammar.sh on $(basename "${f}"): $(sed 's/^ *\[PASS\] //' "${W}/g.log" | cut -c1-110)"
    else echo "  [FAIL] F-U5: check_flip_grammar.sh on $(basename "${f}")"; sed 's/^/    /' "${W}/g.log" | head -6; FAIL=1; fi
done
[ -f "${W}/cap_c/f1_g6.log" ] || { echo "  [FAIL] F-U5: no f1_g6.log capture was written"; FAIL=1; }
# the grammar's unit mutants (spec 3.3): each malformed capture must FAIL the checker
bad() {   # bad <label> <file>
    if bash "${GRAM}" "$2" > "${W}/bad.out" 2>&1; then echo "  [FAIL] grammar: a malformed capture passes (${1})"; FAIL=1
    else echo "  [PASS] grammar: a malformed capture fails (${1}): $(grep -m1 FAIL "${W}/bad.out" | sed 's/^ *\[FAIL\] //' | cut -c1-90)"; fi
}
if [ -f "${W}/cap_c/f1_g6.log" ] && [ -f "${W}/cap_c/f3_dev3.log" ] && [ -f "${W}/cap_l/f4_long.log" ]; then
    C="${W}/cap_c/f1_g6.log"
    # a G6 in a research boot
    { sed -n 1p "${W}/cap_l/f4_long.log"; sed -n '2,$p' "${W}/cap_l/f4_long.log" | sed "0,/^\[BOOT\] 5 /s//$(sed -n '/^\[SMP\] cores/p' "${C}" | sed 's/[\\&/]/\\&/g')\n[BOOT] 5 /"; } > "${W}/m1.log"
    bad "G6 in a research boot" "${W}/m1.log"
    # G6 and a G1 in one default boot
    awk -v g1="$(sed -n '/^\[SMP\] core 1:/p' "${W}/cap_c/f3_dev3.log" | head -1)" '{print} /^\[SMP\] cores/ {print g1}' "${C}" > "${W}/m2.log"
    bad "G6 and a G1 in one default boot" "${W}/m2.log"
    # G6 twice
    awk '{print} /^\[SMP\] cores/ {print}' "${C}" > "${W}/m3.log"
    bad "G6 twice" "${W}/m3.log"
    # a default boot with two core lines
    grep -v '^\[SMP\] core 2:' "${W}/cap_c/f3_dev3.log" > "${W}/m4.log"
    bad "a default boot with two core lines" "${W}/m4.log"
    # arr_us= with a non-digit
    sed 's/arr_us=100/arr_us=1x0/' "${C}" > "${W}/m5.log"
    bad "arr_us= with a non-digit" "${W}/m5.log"
    # hyp=ABD
    sed 's/hyp=ABC/hyp=ABD/' "${C}" > "${W}/m6.log"
    bad "hyp=ABD" "${W}/m6.log"
    # a G6 after marker 5
    awk '/^\[SMP\] cores/ {g=$0; next} {print} /^\[BOOT\] 5 / {print g}' "${C}" > "${W}/m7.log"
    bad "a G6 after marker 5" "${W}/m7.log"
    # lowercase core0-fp=OK
    sed 's/core0-fp=ok/core0-fp=OK/' "${C}" > "${W}/m8.log"
    bad "lowercase core0-fp=OK" "${W}/m8.log"
    # an OFF boot with SMP output, and an OFF boot without any passes
    sed 's/ smp=on / /' "${C}" > "${W}/m9.log"
    bad "SMP output in an OFF boot" "${W}/m9.log"
    printf '%s\n' "=== Aminds IMAGE: r0539-bench-s [layout=default kickstart=yes music=on stages=off disk=x.adf] ===" \
        "[BOOT] 4 MMU and caches ENABLED - this line came through the new mapping" "[BOOT] 5 C environment live, machine model linked" \
        "[R0449 KS] t=5s ratio=100 pmu: inst=1 cyc=2 fifo_empty_drains=0" > "${W}/off.log"
    if bash "${GRAM}" "${W}/off.log" > /dev/null 2>&1; then echo "  [PASS] grammar: an OFF capture without SMP output passes"
    else echo "  [FAIL] grammar: an OFF capture without SMP output fails"; FAIL=1; fi
    # a capture that ends before marker 5 and holds only G6 passes (stated by the checker)
    sed '/^\[BOOT\] 5 /,$d' "${C}" > "${W}/trunc.log"
    if bash "${GRAM}" "${W}/trunc.log" 2>&1 | grep -q "ends before marker 5"; then echo "  [PASS] grammar: a capture that ends before marker 5 passes and says so"
    else echo "  [FAIL] grammar: a truncated capture is not accepted/stated"; FAIL=1; fi
else
    echo "  [FAIL] the captures for the grammar mutants were not written"; FAIL=1
fi
[ "${FAIL}" -eq 0 ] && echo "UNIT TESTS PASS" || echo "UNIT TESTS FAILED"
exit "${FAIL}"
