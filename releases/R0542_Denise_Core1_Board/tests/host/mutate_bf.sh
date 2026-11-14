#!/usr/bin/env bash
#
# mutate_bf.sh - R0542 (ADR-0081 D8.6, D8.8, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c.";
# specs/denise_core1_board.md 4.3): THE MUTANTS OF THE [BF] TESTS. Each mutant must make its test FAIL (KILLED); a declared equivalent is
# reported apart (the precedent of R0532's mutate_window_code.sh, which counts its declared equivalents apart), with the reason in
# test_bf_e2e.c's header, and must SURVIVE - a declared equivalent that fails is itself a finding to read.
#   test_bf_routine (the routine against the exporter's on_line):
#     R1 one wrong colour word in the board's input            (runtime: --mutant=wrong-colour)
#     R2 the check off by one byte: the step-6 rule calls it damaged (runtime: --mutant=check-off-by-one)
#     R3 the vpos rule dropped from bh_frame_row               (board_hash.c, scratch copy)
#   test_bf_e2e (end to end through tools/board_compare.sh; State of the Art, 400 fields, serial and cores):
#     E1 the ordinal off by one (bh_frame_emit starts at 1)    (board_hash.c, scratch copy)
#     E2 the vpos rule dropped, on run R (a RESET instruction mid-field) (board_hash.c, scratch copy)
#     E3 the tap placed after fb_on_line's window returns      (runtime)
#     E4 the window declared in the H image (R-BF-WINDOW)       (runtime)
#     E5 the flag tested only at the 32-step drain (a coarser grain) (runtime)
#     Q1 the flag tested once per line                         (runtime) - [R0555 / ADR-0085 D3 (RATIFIED 2026-11-09): no longer equivalent -
#                                                                the wrapping step no longer waits, so on the cores schedule on_frame can arrive
#                                                                in a step that closes no line and a per-line test reads it late: KILLED by
#                                                                test_bf_e2e. Amended where it lives. Was: DECLARED EQUIVALENT]
#     Q2 the sinks attached before the reset                    (runtime) - DECLARED EQUIVALENT
# The code mutants edit board_hash.c in a scratch copy of the tree (tracked and untracked-not-ignored files), configured once (Release);
# the working tree is never edited. Usage: bash mutate_bf.sh [scratch-dir]     exit 0 iff every mutant is killed and both equivalents
# survive. The Kickstart ROM and the diskettes are read in place by the tests.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
S="${1:-${TMPDIR:-/tmp}/r0542_mutate_bf}"
rm -rf "${S}"; mkdir -p "${S}/tree"; trap 'rm -rf "${S}"' EXIT
( cd "${ROOT}" && git ls-files -z --cached --others --exclude-standard | grep -zv -e '^golden/' -e '^logs/' | tar --null -T - -c ) | tar -x -C "${S}/tree"
cmake -S "${S}/tree" -B "${S}/build" -DCMAKE_BUILD_TYPE=Release > "${S}/configure.log" 2>&1 || { echo "[FAIL] configure the scratch tree"; tail -5 "${S}/configure.log"; exit 2; }
B="${S}/build"; BH="${S}/tree/src/hal/rpi4/board_hash.c"
cp "${BH}" "${S}/board_hash.c.orig"
build() { cmake --build "${B}" -j4 --target test_bf_routine test_cores_bf_e2e refexport_new oracle > "${S}/build.log" 2>&1; }
build || { echo "[FAIL] the scratch build"; tail -5 "${S}/build.log"; exit 2; }
KILLED=0; TOTAL=0; EQ_OK=0; BAD=0
export TMPDIR="${S}"
runt() {   # runt <id> <description> <expect: kill|equivalent> <command...>
    local id="$1" d="$2" ex="$3"; shift 3
    local out rc
    out="$("$@" 2>&1)"; rc=$?
    if [ "${ex}" = kill ]; then
        TOTAL=$((TOTAL + 1))
        if [ "${rc}" -ne 0 ]; then KILLED=$((KILLED + 1)); echo "  [KILLED] ${id} ${d}: $(printf '%s\n' "${out}" | grep -m1 -E 'FAIL at|DAMAGED|\[FAIL\]' | cut -c1-160)"
        else echo "  [SURVIVED] ${id} ${d}"; fi
    else
        if [ "${rc}" -eq 0 ]; then EQ_OK=$((EQ_OK + 1)); echo "  [EQUIVALENT] ${id} ${d}: survives, as declared ($(printf '%s\n' "${out}" | grep -m1 '^BF:'))"
        else BAD=1; echo "  [FAIL] ${id} ${d}: a declared equivalent was killed - read it: $(printf '%s\n' "${out}" | grep -m1 -E 'FAIL at|DAMAGED|\[FAIL\]' | cut -c1-160)"; fi
    fi
}
codemut() {   # codemut <old> <new>: edit the scratch board_hash.c (the first occurrence must exist) and rebuild
    cp "${S}/board_hash.c.orig" "${BH}"
    python3 -I -B -c 'import sys; p,o,n=sys.argv[1:4]; t=open(p).read(); assert o in t, ("anchor missing", o[:60]); open(p,"w").write(t.replace(o,n,1))' "${BH}" "$1" "$2" || return 1
    build
}
E2E="${B}/test_cores_bf_e2e --title sota --fields 400"
E2R="${B}/test_cores_bf_e2e --title reset"
echo "=== R0542 mutate_bf.sh: the mutants of test_bf_routine and test_bf_e2e (ADR-0081 D8.6, D8.8) ==="
runt identity-routine "the routine test on the tree as it is" equivalent "${B}/test_bf_routine"
runt identity-e2e "the end-to-end test on the tree as it is (State of the Art, 400 fields, both schedules)" equivalent ${E2E}
runt identity-e2r "the end-to-end test on the tree as it is (run R, 30 fields, both schedules)" equivalent ${E2R}
runt R1 "one wrong colour word in the board's input" kill "${B}/test_bf_routine" --mutant=wrong-colour
runt R2 "the check off by one byte (damaged by step 6's rule)" kill "${B}/test_bf_routine" --mutant=check-off-by-one
runt E3 "the tap after fb_on_line's window returns" kill ${E2E} --mutant=tap-after-window
runt E4 "the window declared in the H image (R-BF-WINDOW)" kill ${E2E} --mutant=window-declared
runt E5 "the flag tested only at the 32-step drain" kill ${E2E} --mutant=flag-at-drain
runt Q1 "the flag tested once per line (R0555: no longer equivalent)" kill ${E2E} --mutant=flag-per-line
runt Q2 "the sinks attached before the reset" equivalent ${E2E} --mutant=sinks-before-reset
if codemut '    if ((flags & 1u) != 0u) {
        vpos = 0u;' '    if ((flags & 1u) != 0u) {
        (void)vpos;   /* MUTANT R3/E2: the vpos rule dropped */'; then
    runt R3 "the vpos rule dropped (test_bf_routine)" kill "${B}/test_bf_routine"
    runt E2 "the vpos rule dropped (test_bf_e2e, run R: a RESET instruction mid-field)" kill ${E2R}
else echo "  [FAIL] R3/E2: the scratch build of the mutant failed"; TOTAL=$((TOTAL + 2)); fi
if codemut 'static uint64_t g_bf_n;' 'static uint64_t g_bf_n = 1u;'; then
    runt E1 "the ordinal off by one" kill ${E2E}
else echo "  [FAIL] E1: the scratch build of the mutant failed"; TOTAL=$((TOTAL + 1)); fi
echo "mutate_bf: ${KILLED}/${TOTAL} killed; ${EQ_OK} identity runs and declared equivalents survive as declared (of 4; R0555: Q1 moved to the kills)"
[ "${KILLED}" -eq "${TOTAL}" ] && [ "${EQ_OK}" -eq 4 ] && [ "${BAD}" -eq 0 ]
