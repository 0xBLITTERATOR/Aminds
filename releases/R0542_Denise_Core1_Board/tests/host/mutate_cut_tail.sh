#!/usr/bin/env bash
#
# mutate_cut_tail.sh - R0542 (Francesco's ruling 2026-10-12, "R0542 riga tagliata: a."): THE MUTANTS OF THE CUT-TAIL RULE. The rule has two
# conditions - only the capture's FINAL line, and only if the file does not end with a newline - and lives in four places (each marks the
# two conditions CT-UNTERMINATED and CT-LASTONLY): tools/board_compare.sh (cut_tail), tests/check_cores_log_grammar.sh, and the sitting rule's
# two readers (cores_sitting_rule.py's split_tail, cores_sitting_rule_b2.sh); and, R0542 Part B, a fifth: sitting (c)'s second reader
# cores_sitting_rule_c2.sh (sitting (c)'s first reader is cores_sitting_rule.py's mode c, which shares split_tail; the selftest of that file
# runs both sittings' cases, each through its second reader). For each place and each condition, a scratch copy with that
# condition dropped (U: any final line is set aside, terminated or not; L: the last two lines are set aside) must make that place's selftest
# FAIL (KILLED); the identity copy must pass. The working tree is never edited. The oracle: ORACLE (default build_verify/oracle).
# Usage: bash mutate_cut_tail.sh        exit 0 iff the four identities pass and all eight mutants are killed
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
S="$(mktemp -d "${TMPDIR:-/tmp}/r0542_mutate_cut.XXXXXX")"; trap 'rm -rf "${S}"' EXIT
export ORACLE="${ORACLE:-${ROOT}/build_verify/oracle}"
REL=releases/R0542_Denise_Core1_Board/tests/host
fresh() {   # a scratch root with the real files (copies of the four, symlinks for what they only read)
    rm -rf "${S}/r"; mkdir -p "${S}/r/tools" "${S}/r/tests" "${S}/r/${REL}" "${S}/r/releases" "${S}/r/src/hal"
    cp "${ROOT}/tools/board_compare.sh" "${S}/r/tools/"; cp "${ROOT}/tests/check_cores_log_grammar.sh" "${S}/r/tests/"
    cp "${HERE}/cores_sitting_rule.py" "${HERE}/cores_sitting_rule_b2.sh" "${HERE}/cores_sitting_rule_c2.sh" "${S}/r/${REL}/"
    ln -s "${ROOT}/releases/R0539_SMP_Flip" "${S}/r/releases/R0539_SMP_Flip"; ln -s "${ROOT}/src/hal/rpi4" "${S}/r/src/hal/rpi4"
}
edit() {   # edit <file> <old> <new>: the first occurrence must exist
    python3 -I -B -c 'import sys; p,o,n=sys.argv[1:4]; t=open(p).read(); assert o in t, ("anchor missing", o[:60]); open(p,"w").write(t.replace(o,n,1))' "$1" "$2" "$3"
}
KILLED=0; TOTAL=0; IDOK=0
run() {   # run <place>: that place's selftest, in the scratch root
    case "$1" in
        bc)  bash "${S}/r/tools/board_compare.sh" --selftest;;
        gr)  bash "${S}/r/tests/check_cores_log_grammar.sh" --selftest;;
        py|b2|c2) python3 -I -B "${S}/r/${REL}/cores_sitting_rule.py" --selftest;;
    esac
}
try() {   # try <place> <id> <description> <file> <old> <new>  ('' old = the identity)
    local place="$1" id="$2" d="$3" f="$4" old="$5" new="$6" out rc
    fresh
    [ -z "${old}" ] || edit "${S}/r/${f}" "${old}" "${new}" || { echo "  [FAIL] ${place}/${id}: the anchor is missing"; TOTAL=$((TOTAL + 1)); return; }
    out="$(run "${place}" 2>&1)"; rc=$?
    if [ -z "${old}" ]; then
        if [ "${rc}" -eq 0 ]; then IDOK=$((IDOK + 1)); echo "  [IDENTITY] ${place}: the selftest passes ($(printf '%s\n' "${out}" | tail -1))"
        else echo "  [FAIL] ${place} identity: ${out##*$'\n'}"; fi
        return
    fi
    TOTAL=$((TOTAL + 1))
    if [ "${rc}" -ne 0 ]; then KILLED=$((KILLED + 1)); echo "  [KILLED] ${place}/${id} ${d}: $(printf '%s\n' "${out}" | grep -m1 -F '[FAIL]' | cut -c1-150)"
    else echo "  [SURVIVED] ${place}/${id} ${d}"; fi
}
echo "=== R0542 mutate_cut_tail.sh: the mutants of the cut-tail rule (Francesco 2026-10-12, \"R0542 riga tagliata: a.\") ==="
try bc id "" tools/board_compare.sh "" ""
try gr id "" tests/check_cores_log_grammar.sh "" ""
try py id "" "${REL}/cores_sitting_rule.py" "" ""
try b2 id "" "${REL}/cores_sitting_rule_b2.sh" "" ""
try c2 id "" "${REL}/cores_sitting_rule_c2.sh" "" ""
try bc U "any final line set aside, terminated or not" tools/board_compare.sh '[ "${last}" != "0a" ] || return 1 ' 'true '
try bc L "the last two lines set aside" tools/board_compare.sh 'head -n -1 "${f}" > "${f}.body"' 'head -n -2 "${f}" > "${f}.body"'
PYU='    if raw != "" and not raw.endswith("\n"):'
PYL='        k = raw.rfind("\n") + 1'
for place in gr py; do
    f="tests/check_cores_log_grammar.sh"; [ "${place}" = py ] && f="${REL}/cores_sitting_rule.py"
    try "${place}" U "any final line set aside, terminated or not" "${f}" "${PYU}" '    if raw != "":
        if raw.endswith("\n"): raw = raw[:-1] + "\001"   # a terminated final line made to look cut'
    try "${place}" L "the last two lines set aside" "${f}" "${PYL}" '        k = raw[:raw.rfind("\n")].rfind("\n") + 1'
done
B2U='if [ -s "${X}/c${i}" ] && [ "$(tail -c 1 "${X}/c${i}" | od -An -tx1 | tr -d '"' \\n'"')" != 0a ]; then'
try b2 U "any final line set aside, terminated or not" "${REL}/cores_sitting_rule_b2.sh" "${B2U}" 'if [ -s "${X}/c${i}" ]; then'
try b2 L "the last two lines set aside" "${REL}/cores_sitting_rule_b2.sh" 'head -n -1 "${X}/c${i}" > "${X}/c${i}.body"' 'head -n -2 "${X}/c${i}" > "${X}/c${i}.body"'
C2U='    if [ -s "${X}/c" ] && [ "$(tail -c 1 "${X}/c" | od -An -tx1 | tr -d '"' \\n'"')" != 0a ]; then'
try c2 U "any final line set aside, terminated or not" "${REL}/cores_sitting_rule_c2.sh" "${C2U}" '    if [ -s "${X}/c" ]; then'
try c2 L "the last two lines set aside" "${REL}/cores_sitting_rule_c2.sh" 'head -n -1 "${X}/c" > "${X}/c.body"' 'head -n -2 "${X}/c" > "${X}/c.body"'
echo "mutate_cut_tail: ${KILLED}/${TOTAL} mutants killed; ${IDOK}/5 identity selftests pass"
[ "${KILLED}" -eq "${TOTAL}" ] && [ "${TOTAL}" -eq 10 ] && [ "${IDOK}" -eq 5 ]
