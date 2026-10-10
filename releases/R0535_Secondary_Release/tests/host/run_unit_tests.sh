#!/usr/bin/env bash
# R0535 (specs/secondary_release.md 5.3) - build and run the unit test T1-T18 (test_smp_rpi4.c, which #includes smp_rpi4.c with
# SMP_HOST_SEAM), under `timeout 20` (a hang is a failure: this is what kills an unbounded wait), then T17's grammar half: the captures the
# test wrote must pass check_log_grammar.sh, and deliberately malformed ones must fail it.
#
# Usage: bash run_unit_tests.sh [repo-root] [smp-source-dir]
#   smp-source-dir   a directory holding the smp_rpi4.c to test (default: <repo>/src/hal/rpi4); the mutation runner points it at a scratch
#                    copy.  uart0.h, smp_layout.h and smp_rpi4.h are taken from the same directory.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${1:-${HERE}/../../../..}" && pwd)"
SRC="${2:-${ROOT}/src/hal/rpi4}"
W="$(mktemp -d "${TMPDIR:-/tmp}/r0535_unit.XXXXXX")"
trap 'rm -rf "${W}"' EXIT
CC=${CC:-cc}
FAIL=0
echo "=== R0535 host unit test T1-T18 (smp_rpi4.c: ${SRC}/smp_rpi4.c) ==="
python3 -I "${HERE}/gen_golden.py" "${W}/golden" || exit 2
# the committed goldens must be what the generator writes (they are reviewed text)
for f in "${W}"/golden/*; do
    cmp -s "$f" "${HERE}/$(basename "$f")" || { echo "  [FAIL] ${HERE}/$(basename "$f") differs from gen_golden.py's output"; FAIL=1; }
done
mkdir -p "${W}/cap"
if ! $CC -std=gnu17 -Wall -Wextra -Werror -O1 -DSMP_HOST_SEAM -DSMP_LONG_LINES "-I${SRC}" "-I${HERE}" -o "${W}/t" "${HERE}/test_smp_rpi4.c" 2> "${W}/cc.log"; then
    echo "  [FAIL] test_smp_rpi4.c does not compile"; head -8 "${W}/cc.log"; exit 1
fi
timeout 20 "${W}/t" "${HERE}" "${W}/cap" > "${W}/out.log" 2>&1
RC=$?
cat "${W}/out.log"
if [ "${RC}" -eq 0 ]; then echo "  [PASS] T1-T16, T18 and the T17 captures written"
elif [ "${RC}" -eq 124 ]; then echo "  [FAIL] the unit test did not finish in 20 s (an unbounded wait)"; FAIL=1
else echo "  [FAIL] the unit test failed (rc ${RC})"; FAIL=1; fi
# T17: the printed output of T1, T3 and T11 is in the grammar
for c in t1 t3 t11; do
    if [ -f "${W}/cap/${c}.log" ] && bash "${HERE}/check_log_grammar.sh" "${W}/cap/${c}.log" > "${W}/g_${c}.log" 2>&1; then
        echo "  [PASS] T17: check_log_grammar.sh on ${c}'s capture: $(sed 's/^ *\[PASS\] //' "${W}/g_${c}.log")"
    else
        echo "  [FAIL] T17: check_log_grammar.sh on ${c}'s capture"; sed 's/^/    /' "${W}/g_${c}.log" 2>/dev/null | head -6; FAIL=1
    fi
done
# T17: deliberately malformed captures fail it
bad() {   # bad <label> <file>
    if bash "${HERE}/check_log_grammar.sh" "$2" > /dev/null 2>&1; then echo "  [FAIL] T17: a malformed capture passes the grammar (${1})"; FAIL=1
    else echo "  [PASS] T17: a malformed capture fails the grammar (${1})"; fi
}
if [ -f "${W}/cap/t1.log" ]; then
    sed '0,/midr=0x00000000410FD083/s//midr=0x00000000410fd083/' "${W}/cap/t1.log" > "${W}/bad1.log";  bad "lowercase hex in a G1 line" "${W}/bad1.log"
    grep -v '^\[SMP\] core 2:' "${W}/cap/t1.log" > "${W}/bad2.log";                                    bad "core 2's line missing" "${W}/bad2.log"
    sed 's/ smp=3\/3 wk=10\/20\/30//' "${W}/cap/t1.log" > "${W}/bad3.log";                              bad "a status line without ST" "${W}/bad3.log"
    sed 's/ smp=on / /' "${W}/cap/t1.log" > "${W}/bad4.log";                                            bad "SMP output in an OFF boot" "${W}/bad4.log"
fi
if [ -f "${W}/cap/t11.log" ]; then
    awk '/t=15/ { sub(/ WARNING smp: core 1 fault[^W]*benchmark=void/, "") } { print }' "${W}/cap/t11.log" > "${W}/bad5.log"
    bad "a latched W1 missing from a later line" "${W}/bad5.log"
fi
printf '%s\n' "=== Aminds IMAGE: r0535-k-off [layout=default kickstart=yes music=on stages=off disk=r0535-none.adf] ===" \
    "[BOOT] 4 MMU and caches ENABLED - this line came through the new mapping" "[BOOT] 5 C environment live, machine model linked" \
    "[R0449 KS] t=5 ratio=100 pmu: inst=1 cyc=2 fifo_empty_drains=0" > "${W}/off.log"
if bash "${HERE}/check_log_grammar.sh" "${W}/off.log" > /dev/null 2>&1; then echo "  [PASS] T17: an OFF capture without SMP output passes"
else echo "  [FAIL] T17: an OFF capture without SMP output fails the grammar"; FAIL=1; fi
[ "${FAIL}" -eq 0 ] && echo "UNIT TESTS PASS" || echo "UNIT TESTS FAILED"
exit "${FAIL}"
