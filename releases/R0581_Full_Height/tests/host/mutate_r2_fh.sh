#!/usr/bin/env bash
# mutate_r2_fh.sh - R0581 Gate 3 ROUND 2 (Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)": the lightening of core 0's
# draw, every pixel identical; docs/gate3/round2_design.txt section 6, T-R2-MUT). Model in force: Opus 5.5.
# mutate_full_height.sh's shape (its framework copied here, that file not edited): each mutant is one exact text edit of a scratch copy of src/ and
# include/; M0 (no edit) must pass every runner; every mutant must be KILLED by at least one of the runners its row names (a runner that cannot build,
# hangs past its timeout or returns non-zero counts as a kill; an edit whose anchor is not found the stated number of times is an ERROR of this script).
# Runners: R2ID = run_r2_identity.sh (the differential identity against round 1, with its R2_EXPECT alignment checks); SHAPE = check_r2_draw.py;
# FH = run_full_height_tests.sh (round 1's own oracle tests, T-* of the tall frame).
# DECLARED EQUIVALENT (run, expected to survive the behavioural runners, reported as such, and killed by the structural pin named):
#   MR6   the remainder loop restarting at column 0 after the quads: it stores again, in the same order, the same words the quads stored, so no byte of the
#         buffer differs (a cost change only - it undoes the round); check_r2_draw.py R5 pins the call-then-`for (; x < n; x++)` text.
# Usage: bash mutate_r2_fh.sh [MR-id ...]      (no id: M0 and every MR)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
export TMPDIR="${TMPDIR:-/tmp}"
W="$(mktemp -d "${TMPDIR}/r0581_r2mut.XXXXXX")"; trap 'rm -rf "${W}"' EXIT
export W
ERR=0; SURV=0; KILLED=0; TOTAL=0; EQUIV=0
fresh() { rm -rf "${W}/t"; mkdir -p "${W}/t"; cp -r "${ROOT}/src" "${ROOT}/include" "${W}/t/"; ln -s "${ROOT}/releases" "${W}/t/releases"; }
edit() { editn "$1" "$2" 0 "$3" "$4"; }
editn() {
    python3 - "$@" <<'PY' || { echo "  ERROR (script): edit anchor not found: $1 / $(printf '%s' "$4" | head -c 80)"; ERR=$((ERR+1)); }
import sys, os
f, cnt, nth, old, new = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4], sys.argv[5]
path = os.path.join(os.environ['W'], 't', f)
t = open(path, encoding='utf-8').read()
if t.count(old) != cnt: sys.exit('count %d != %d' % (t.count(old), cnt))
if nth == 0:
    t = t.replace(old, new)
else:
    i = -1
    for _ in range(nth): i = t.index(old, i + 1)
    t = t[:i] + new + t[i + len(old):]
open(path, 'w', encoding='utf-8').write(t)
PY
}
run_runner() {   # $1 = name -> rc
    local S="${W}/t/src/hal/rpi4" I="${W}/t/include"
    case "$1" in
        R2ID)  R0581_SRC="${S}" R0581_INC="${I}" timeout 300 bash "${HERE}/run_r2_identity.sh" >/dev/null 2>&1 ;;
        SHAPE) timeout 120 python3 -I -B "${HERE}/check_r2_draw.py" "${S}/am_fb_rpi4.c" >/dev/null 2>&1 ;;
        FH)    R0581_SRC="${S}" R0581_INC="${I}" timeout 300 bash "${HERE}/run_full_height_tests.sh" >/dev/null 2>&1 ;;
    esac
}
verdict() {   # verdict <id> <description> <runner...>
    local id="$1" d="$2"; shift 2; local r hit=""
    TOTAL=$((TOTAL+1))
    for r in "$@"; do
        if ! run_runner "${r}"; then hit="${r}"; break; fi
    done
    if [ "${id}" = M0 ]; then
        [ -z "${hit}" ] && echo "  as required  M0: the unmutated copy passes ${*}" || { echo "  *** M0 FAILS ${hit}: the harness itself is broken"; SURV=$((SURV+1)); }
    elif [ -n "${hit}" ]; then echo "  killed   ${id} ${d}  [by ${hit}]"; KILLED=$((KILLED+1))
    else echo "  *** SURVIVED  ${id} ${d}  [ran ${*}]"; SURV=$((SURV+1)); fi
}
equivalent() {   # equivalent <id> <description> <behavioural runners...> -- <structural pin>
    local id="$1" d="$2"; shift 2; local hit="" pin=""
    TOTAL=$((TOTAL+1))
    while [ $# -gt 0 ] && [ "$1" != "--" ]; do if ! run_runner "$1"; then hit="$1"; fi; shift; done
    [ $# -gt 0 ] && shift
    [ $# -gt 0 ] && { pin="$1"; run_runner "${pin}" && pin="${pin}:SURVIVED" || pin="${pin}:killed"; }
    if [ -z "${hit}" ] && [ "${pin#*:}" = killed ]; then echo "  EQUIVALENT (declared) ${id} ${d}  [behaviour unchanged; structural pin ${pin}]"; EQUIV=$((EQUIV+1))
    else echo "  *** DECLARATION WRONG ${id} ${d}  [behavioural kill: ${hit:-none}; pin ${pin}]"; SURV=$((SURV+1)); fi
}
SEL="$*"
sel() { [ -z "${SEL}" ] && return 0; case " ${SEL} " in *" $1 "*) return 0;; esac; return 1; }
C=src/hal/rpi4/am_fb_rpi4.c
sel M0    && { fresh; verdict M0 "" R2ID SHAPE FH; }
sel MR1   && { fresh; editn $C 2 1 '(unsigned __int128)a | ((unsigned __int128)b << 64)' '(unsigned __int128)b | ((unsigned __int128)a << 64)'; verdict MR1 "the halves swapped (woven quads)" R2ID FH; }
sel MR1b  && { fresh; editn $C 2 2 '(unsigned __int128)a | ((unsigned __int128)b << 64)' '(unsigned __int128)b | ((unsigned __int128)a << 64)'; verdict MR1b "the halves swapped (doubled quads)" R2ID FH; }
sel MR2   && { fresh; editn $C 2 1 '((uint64_t)g_xrgb_lut[s[1] & 0x0FFFu] << 32)' '((uint64_t)g_xrgb_lut[s[1] & 0x0FFFu] << 16)'; verdict MR2 "a shift of 16 for 32 (woven, column 1)" R2ID FH; }
sel MR2b  && { fresh; editn $C 2 2 '((uint64_t)g_xrgb_lut[s[3] & 0x0FFFu] << 32)' '((uint64_t)g_xrgb_lut[s[3] & 0x0FFFu] << 16)'; verdict MR2b "a shift of 16 for 32 (doubled, column 3)" R2ID FH; }
sel MR3   && { fresh; editn $C 2 1 'g_xrgb_lut[s[2] & 0x0FFFu]' 'g_xrgb_lut[s[2] & 0x00FFu]'; verdict MR3 "the mask narrowed (woven, column 2)" R2ID FH; }
sel MR3b  && { fresh; editn $C 2 2 'g_xrgb_lut[s[0] & 0x0FFFu]' 'g_xrgb_lut[s[0] & 0x0FFFu & 0x7FFu]'; verdict MR3b "the mask narrowed (doubled, column 0)" R2ID FH; }
sel MR4   && { fresh; editn $C 2 1 '    return n & ~3u;' '    return n & ~1u;'; verdict MR4 "n & ~3 returned as n & ~1 (woven: two columns skipped)" R2ID FH; }
sel MR4b  && { fresh; editn $C 2 2 '    return n & ~3u;' '    return n;'; verdict MR4b "n returned (doubled: the remainder skipped)" R2ID FH; }
sel MR4c  && { fresh; editn $C 2 1 '    const uint16_t *e = src + (n & ~3u);' '    const uint16_t *e = src + ((n + 3u) & ~3u);'; verdict MR4c "the quads run past n (woven)" R2ID FH; }
sel MR4d  && { fresh; editn $C 2 2 '    const uint16_t *e = src + (n & ~3u);' '    const uint16_t *e = src + ((n + 3u) & ~3u);'; verdict MR4d "the quads run past n (doubled)" R2ID FH; }
sel MR5   && { fresh; editn $C 2 1 '        for (; x < n; x++) {' '        for (x = n; x < n; x++) {'; verdict MR5 "the remainder skipped (woven body's loop)" R2ID FH; }
sel MR5b  && { fresh; edit $C 1 '    for (; x < n; x++) {
        volatile uint32_t *px' '    for (x = n; x < n; x++) {
        volatile uint32_t *px'; verdict MR5b "the remainder skipped (doubled body's loop)" R2ID FH; }
sel MR6   && { fresh; edit $C 1 '        x = fb_head_quads1(row, line->colour + first, n);
        for (; x < n; x++) {' '        x = fb_head_quads1(row, line->colour + first, n);
        for (x = 0u; x < n; x++) {'; equivalent MR6 "the remainder restarting at column 0 (woven)" R2ID FH -- SHAPE; }
sel MR7   && { fresh; edit $C 1 '        *(volatile unsigned __int128 *)d2 = q;' '        *(volatile unsigned __int128 *)d = q;'; verdict MR7 "the second row given the first row's pointer" R2ID FH; }
sel MR8   && { fresh; editn $C 1 1 '    if (((uintptr_t)row & 15u) != 0u) {' '    if (0) {'; verdict MR8 "the alignment guard dropped (woven)" R2ID SHAPE; }
sel MR8b  && { fresh; edit $C 1 '    if ((((uintptr_t)row | (uintptr_t)row2) & 15u) != 0u) {' '    if (((uintptr_t)row & 15u) != 0u) {'; verdict MR8b "the doubled guard testing the first row only" R2ID SHAPE; }
sel MR9   && { fresh; edit $C 1 '    if (((uintptr_t)row & 15u) != 0u) {' '    if (((uintptr_t)row & 7u) != 0u) {'; verdict MR9 "the guard widened to 8-byte alignment (woven)" R2ID SHAPE; }
sel MR10  && { fresh; edit $C 1 '    if ((((uintptr_t)row | (uintptr_t)row2) & 15u) != 0u) {' '    if ((((uintptr_t)row | (uintptr_t)row2) & 15u) == 0u) {'; verdict MR10 "the guard inverted (doubled)" R2ID SHAPE; }
sel MR11  && { fresh; editn $C 2 1 '        d += 16;' '        d += 8;'; verdict MR11 "the destination advanced by 8 (woven)" R2ID FH; }
sel MR12  && { fresh; edit $C 1 '        d2 += 16;' '        d2 += 12;'; verdict MR12 "the second row's destination advanced by 12" R2ID FH; }
sel MR13  && { fresh; edit $C 1 '        x = fb_head_quads1(row, line->colour + first, n);' '        x = fb_head_quads1(row, line->colour, n);'; verdict MR13 "the woven quads read from period 0 (first dropped)" R2ID FH; }
sel MR13b && { fresh; edit $C 1 '    x = fb_head_quads2(row, row2, line->colour + first, n);' '    x = fb_head_quads2(row, row2, line->colour + first + 1u, n);'; verdict MR13b "the doubled quads read one period late" R2ID FH; }
sel MR14  && { fresh; editn $C 2 1 '        s += 4;' '        s += 2;'; verdict MR14 "the source advanced by 2 (woven)" R2ID FH; }
echo "mutants: ${KILLED} killed, ${EQUIV} declared equivalent, ${SURV} survived (or M0 failed, or a declaration wrong), ${ERR} script errors, of ${TOTAL} runs"
[ "${SURV}" -eq 0 ] && [ "${ERR}" -eq 0 ] && echo "R0581 round-2 mutants: ALL KILLED (equivalents as declared), M0 PASSES" && exit 0
echo "R0581 round-2 mutants: FAILED"; exit 1
