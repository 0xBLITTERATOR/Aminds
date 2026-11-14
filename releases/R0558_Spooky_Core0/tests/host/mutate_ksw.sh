#!/usr/bin/env bash
#
# mutate_ksw.sh - R0558 (ADR-0085 Amendment A2, RATIFIED by Francesco 2026-11-14, "R0558: Q1 b, ... Q5 sì"): THE FOUR MUTANTS OF THE SWITCH
# BRACKET (test_ksw.c), in the manner of R0542's mutate_k_instrument.sh: one edit of a scratch copy of src/hal/rpi4/board_cores.c (the
# working tree is never edited), test_ksw.c compiled against the copy as the K image, and it must FAIL (KILLED); the identity must pass.
#   1 the bracket arms on every call (A2.1 undone: a call that changes nothing is counted)
#   2 the arming test inverted (only a call that changes nothing is counted)
#   3 the class arguments compared as integers, not truth values (1 against 2 reads as a change)
#   4 end counts without the armed test (an end that no begin armed adds a stale interval)
# plus the stage's call: guest.c must pass the machine's class and the requested one (a structural check, with its own mutant 5: the pair
# written as begin(1, want_p), a constant standing for the class that ends).
# Usage: bash mutate_ksw.sh        exit 0 iff the identity passes and all five are killed. Needs a host C compiler (cc).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
S="$(mktemp -d "${TMPDIR:-/tmp}/r0558_mutate_ksw.XXXXXX")"; trap 'rm -rf "${S}"' EXIT
CC="${CC:-cc}"
SRC="${ROOT}/src/hal/rpi4/board_cores.c"; GST="${ROOT}/src/hal/rpi4/guest.c"
edit() { python3 -I -B -c 'import sys; p,o,n=sys.argv[1:4]; t=open(p).read(); assert o in t, ("anchor missing", o[:70]); open(p,"w").write(t.replace(o,n,1))' "$1" "$2" "$3"; }
build_run() {
    "${CC}" -std=c11 -O2 -Wall -Wextra -Werror -I"${ROOT}/include" -I"${ROOT}/src/hal/rpi4" -DAM_CORES=1 -DAM_CORES_SWITCH=1 -DBOARD_CORES_HOST_SEAM=1 \
        "${HERE}/test_ksw.c" "$1" -o "${S}/t" > "${S}/cc.log" 2>&1 || { echo "    (did not compile: $(head -2 "${S}/cc.log" | tr '\n' ' '))"; return 2; }
    "${S}/t" > "${S}/out.log" 2>&1
}
structure() {   # structure <guest.c copy>: the stage's bracket reads the machine's class and the requested one
    grep -qF 'board_cores_k_switch_begin(m->bus.den_cores != 0u, want_p);' "$1" && grep -qF 'cs = am_machine_cores_set_class(m, want_p);' "$1"
}
KILLED=0; TOTAL=0
echo "=== R0558 mutate_ksw.sh: the four mutants of the switch bracket and the stage's call (ADR-0085 A2) ==="
cp "${SRC}" "${S}/bc.c"
if build_run "${S}/bc.c"; then echo "  [IDENTITY] test_ksw passes on the unmutated copy ($(tail -1 "${S}/out.log"))"; IDOK=1; else echo "  [FAIL] the identity: $(tail -1 "${S}/out.log")"; IDOK=0; fi
if structure "${GST}"; then echo "  [IDENTITY] guest.c brackets with the machine's class and the requested one"; else echo "  [FAIL] the identity: guest.c's bracket"; IDOK=0; fi
try() {
    local n="$1" d="$2" rc
    cp "${SRC}" "${S}/bc.c"; edit "${S}/bc.c" "$3" "$4" || { echo "  [FAIL] mutant ${n}: anchor missing"; TOTAL=$((TOTAL + 1)); return; }
    TOTAL=$((TOTAL + 1)); build_run "${S}/bc.c"; rc=$?
    if [ "${rc}" -eq 1 ]; then KILLED=$((KILLED + 1)); echo "  [KILLED] ${n} ${d}: $(grep -m1 -F '[FAIL]' "${S}/out.log" | cut -c1-140)"
    else echo "  [SURVIVED] ${n} ${d} (rc ${rc})"; fi
}
try 1 "the bracket arms on every call" 'g_bck.sw_armed = ((cur_p != 0) != (want_p != 0));' 'g_bck.sw_armed = ((cur_p != 0) != (want_p != 0)) || 1;'
try 2 "the arming test inverted" 'g_bck.sw_armed = ((cur_p != 0) != (want_p != 0));' 'g_bck.sw_armed = ((cur_p != 0) == (want_p != 0));'
try 3 "the classes compared as integers" 'g_bck.sw_armed = ((cur_p != 0) != (want_p != 0));' 'g_bck.sw_armed = (cur_p != want_p);'
try 4 "end counts without the armed test" '    if (!g_bck.sw_armed) {
        return;
    }
    g_bck.sw_armed = 0;' '    g_bck.sw_armed = 0;'
TOTAL=$((TOTAL + 1)); cp "${GST}" "${S}/g.c"; edit "${S}/g.c" 'board_cores_k_switch_begin(m->bus.den_cores != 0u, want_p);' 'board_cores_k_switch_begin(1, want_p);'
if structure "${S}/g.c"; then echo "  [SURVIVED] 5 the constant class in the stage's call"; else KILLED=$((KILLED + 1)); echo "  [KILLED] 5 the constant class in the stage's call: the structure check fails"; fi
echo "=== ${KILLED} of ${TOTAL} mutants killed ==="
[ "${IDOK}" -eq 1 ] && [ "${KILLED}" -eq "${TOTAL}" ]
