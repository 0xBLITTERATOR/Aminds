#!/usr/bin/env bash
#
# mutate_probe.sh - R0558 (ADR-0085 Amendment A3 S1, RATIFIED by Francesco 2026-11-14, "R0558: L1 c0, L2 5, A3 a"): THE MUTANTS OF THE S1 ADDITIONS (test_probe.c), in the form of
# mutate_ksw.sh: one edit of a scratch copy of src/hal/rpi4/board_cores.c (the working tree is never edited), test_probe.c compiled against the copy as the S1 image, and it must
# FAIL (KILLED); the identity must pass.
#   1 the pace bracket counts its iterations twice
#   2 tmaxf off by one (the field before the read)
#   3 tmaxf of the LAST of a tie (>= for >)
#   4 nb counts a T of exactly the edge (>= for >)
#   5 the pace end counts without the armed test (an end that no begin armed adds a stale interval)
#   6 BCK_NB_EDGE moved by one (the printed edge and the count change)
#   7 the pace bracket's ticks are not added to the interval (pw_t dropped)
# The structure mutants (the probe table, BCK_NB_EDGE against the reader, the call order, the OFF view) are in check_r0558_structure.sh --selftest.
# Usage: bash mutate_probe.sh        exit 0 iff the identity passes and all seven are killed. Needs a host C compiler (cc).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
S="$(mktemp -d "${TMPDIR:-/tmp}/r0558_mutate_probe.XXXXXX")"; trap 'rm -rf "${S}"' EXIT
CC="${CC:-cc}"
SRC="${ROOT}/src/hal/rpi4/board_cores.c"
edit() { python3 -I -B -c 'import sys; p,o,n=sys.argv[1:4]; t=open(p).read(); assert o in t, ("anchor missing", o[:70]); open(p,"w").write(t.replace(o,n,1))' "$1" "$2" "$3"; }
build_run() {
    "${CC}" -std=c11 -O2 -Wall -Wextra -Werror ${EXTRA_I:-} -I"${ROOT}/include" -I"${ROOT}/src/hal/rpi4" -DAM_CORES=1 -DAM_CORES_SWITCH=1 -DAM_CORES_K_ALLP=1 -DAM_CORES_K_PROBE=1 -DBOARD_CORES_HOST_SEAM=1 \
        "${HERE}/test_probe.c" "$1" -o "${S}/t" > "${S}/cc.log" 2>&1 || { echo "    (did not compile: $(head -2 "${S}/cc.log" | tr '\n' ' '))"; return 2; }
    "${S}/t" > "${S}/out.log" 2>&1
}
KILLED=0; TOTAL=0
echo "=== R0558 mutate_probe.sh: the seven mutants of the S1 additions (ADR-0085 A3) ==="
cp "${SRC}" "${S}/bc.c"
if build_run "${S}/bc.c"; then echo "  [IDENTITY] test_probe passes on the unmutated copy ($(tail -1 "${S}/out.log"))"; IDOK=1; else echo "  [FAIL] the identity: $(tail -1 "${S}/out.log")"; IDOK=0; fi
try() {
    local n="$1" d="$2" rc
    cp "${SRC}" "${S}/bc.c"; edit "${S}/bc.c" "$3" "$4" || { echo "  [FAIL] mutant ${n}: anchor missing"; TOTAL=$((TOTAL + 1)); return; }
    TOTAL=$((TOTAL + 1)); build_run "${S}/bc.c"; rc=$?
    if [ "${rc}" -eq 1 ]; then KILLED=$((KILLED + 1)); echo "  [KILLED] ${n} ${d}: $(grep -m1 -F '[FAIL]' "${S}/out.log" | cut -c1-140)"
    else echo "  [SURVIVED] ${n} ${d} (rc ${rc})"; fi
}
try 1 "iterations counted twice" 'g_bck.pw_i += iterations;' 'g_bck.pw_i += 2u * iterations;'
try 2 "tmaxf off by one" 'a->tmaxf = watch_fields;' 'a->tmaxf = watch_fields - 1u;'
try 3 "tmaxf of the last of a tie" '        if (T > a->tmax) {
            a->tmax = T;
#ifdef AM_CORES_K_PROBE' '        if (T >= a->tmax) {
            a->tmax = T;
#ifdef AM_CORES_K_PROBE'
try 4 "nb counts T = edge" 'if (T > BCK_NB_EDGE) {' 'if (T >= BCK_NB_EDGE) {'
try 5 "the pace end without the armed test" '    if (!g_bck.pw_armed) {
        return;                                               /* an end that no begin armed adds nothing */
    }
    g_bck.pw_armed = 0;' '    g_bck.pw_armed = 0;'
# mutant 6 edits the HEADER: a scratch copy of board_cores.h first on the include path
cp "${ROOT}/src/hal/rpi4/board_cores.h" "${S}/board_cores.h"; edit "${S}/board_cores.h" '#define BCK_NB_EDGE 96450u' '#define BCK_NB_EDGE 96451u'
TOTAL=$((TOTAL + 1)); cp "${SRC}" "${S}/bc.c"; EXTRA_I="-I${S}" build_run "${S}/bc.c"; rc=$?
if [ "${rc}" -eq 1 ]; then KILLED=$((KILLED + 1)); echo "  [KILLED] 6 BCK_NB_EDGE moved: $(grep -m1 -F '[FAIL]' "${S}/out.log" | cut -c1-140)"; else echo "  [SURVIVED] 6 BCK_NB_EDGE moved (rc ${rc})"; fi
unset EXTRA_I
try 7 "the pace ticks dropped" 'a->pw_t += g_bck.pw_t;' 'a->pw_t += 0u;'
echo "=== ${KILLED} of ${TOTAL} mutants killed ==="
[ "${IDOK}" -eq 1 ] && [ "${KILLED}" -eq "${TOTAL}" ]
