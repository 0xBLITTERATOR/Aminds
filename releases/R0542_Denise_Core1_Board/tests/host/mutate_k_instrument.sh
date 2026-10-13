#!/usr/bin/env bash
#
# mutate_k_instrument.sh - R0542 Part B (ADR-0081 D10.9, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a;
# A-Q3 c."; specs/denise_core1_board.md 6.4): THE SIX MUTANTS OF THE K INSTRUMENT'S HOST TEST. Each is one edit of a scratch copy of
# src/hal/rpi4/board_cores.c (the working tree is never edited); test_k_instrument.c is compiled against the copy (the K image's
# definitions, BOARD_CORES_HOST_SEAM) and must FAIL (KILLED); the identity copy must pass.
#   1 the print interval counted (revision 1's rule: counted iff the taint was 0 at the interval's START)
#   2 lines summed over all intervals (counted or not)
#   3 the first interval counted (no previous read required)
#   4 the class attributed after the switch (the class the read sets, not the class that ended)
#   5 the taint tested after the decrement
#   6 lag as an unguarded unsigned subtraction (pub - replayed_serial with a stale pub wraps)
# Usage: bash mutate_k_instrument.sh        exit 0 iff the identity passes and all six are killed. Needs a host C compiler (cc).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
S="$(mktemp -d "${TMPDIR:-/tmp}/r0542_mutate_k.XXXXXX")"; trap 'rm -rf "${S}"' EXIT
CC="${CC:-cc}"
SRC="${ROOT}/src/hal/rpi4/board_cores.c"
edit() {   # edit <file> <old> <new>: the first occurrence must exist
    python3 -I -B -c 'import sys; p,o,n=sys.argv[1:4]; t=open(p).read(); assert o in t, ("anchor missing", o[:70]); open(p,"w").write(t.replace(o,n,1))' "$1" "$2" "$3"
}
build_run() {   # build_run <board_cores.c copy> -> the test's exit status (2: it did not compile)
    "${CC}" -std=c11 -O2 -Wall -Wextra -Werror -I"${ROOT}/include" -I"${ROOT}/src/hal/rpi4" -DAM_CORES=1 -DAM_CORES_SWITCH=1 -DBOARD_CORES_HOST_SEAM=1 \
        "${HERE}/test_k_instrument.c" "$1" -o "${S}/t" > "${S}/cc.log" 2>&1 || { echo "    (did not compile: $(head -2 "${S}/cc.log" | tr '\n' ' '))"; return 2; }
    "${S}/t" > "${S}/out.log" 2>&1
}
KILLED=0; TOTAL=0
echo "=== R0542 mutate_k_instrument.sh: the six mutants of the K instrument (ADR-0081 D10.9) ==="
cp "${SRC}" "${S}/bc.c"
if build_run "${S}/bc.c"; then echo "  [IDENTITY] the test passes on the unmutated copy ($(tail -1 "${S}/out.log"))"; IDOK=1; else echo "  [FAIL] the identity: $(tail -1 "${S}/out.log")"; IDOK=0; fi
try() {   # try <n> <description> <old> <new> [<old2> <new2>]
    local n="$1" d="$2" rc
    cp "${SRC}" "${S}/bc.c"
    edit "${S}/bc.c" "$3" "$4" || { echo "  [FAIL] mutant ${n}: anchor missing"; TOTAL=$((TOTAL + 1)); return; }
    [ $# -ge 6 ] && { edit "${S}/bc.c" "$5" "$6" || { echo "  [FAIL] mutant ${n}: second anchor missing"; TOTAL=$((TOTAL + 1)); return; }; }
    TOTAL=$((TOTAL + 1))
    build_run "${S}/bc.c"; rc=$?
    if [ "${rc}" -eq 1 ]; then KILLED=$((KILLED + 1)); echo "  [KILLED] ${n} ${d}: $(grep -m1 -F '[FAIL]' "${S}/out.log" | cut -c1-140)"
    else echo "  [SURVIVED] ${n} ${d} (rc ${rc})"; fi
}
TEST='    counted = g_bck.have && g_bck.taint == 0u;                /* D10.6: tested at the read that ends the interval, before the decrement */
    if (g_bck.taint != 0u) {
        g_bck.taint--;
    }'
try 1 "the print interval counted (the taint read at the interval's start)" "${TEST}" '    static unsigned taint_at_start;
    counted = g_bck.have && taint_at_start == 0u;
    if (g_bck.taint != 0u) {
        g_bck.taint--;
    }
    taint_at_start = g_bck.taint;'
try 2 "lines summed over all intervals" '        a->lines += lines;
' '' '    g_bck.have = 1;
' '    if (g_bck.have) g_bck.acc[g_bck.cur_s].lines += watch_serial - g_bck.serial;
    g_bck.have = 1;
'
try 3 "the first interval counted" '    counted = g_bck.have && g_bck.taint == 0u;' '    counted = g_bck.taint == 0u;'
try 4 "the class attributed after the switch" '        bck_acc_t *a = &g_bck.acc[g_bck.cur_s];' '        bck_acc_t *a = &g_bck.acc[board_cores_k_class(watch_fields) ? BCK_P : BCK_S];'
try 5 "the taint tested after the decrement" "${TEST}" '    if (g_bck.taint != 0u) {
        g_bck.taint--;
    }
    counted = g_bck.have && g_bck.taint == 0u;'
try 6 "lag as an unguarded unsigned subtraction" '    lag = o->pub > o->repl ? o->pub - o->repl : 0u;' '    lag = o->pub - o->repl;'
echo "mutate_k_instrument: ${KILLED}/${TOTAL} mutants killed; identity $([ "${IDOK}" -eq 1 ] && echo passes || echo FAILS)"
[ "${KILLED}" -eq "${TOTAL}" ] && [ "${TOTAL}" -eq 6 ] && [ "${IDOK}" -eq 1 ]
