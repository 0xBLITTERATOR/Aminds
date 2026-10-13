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
# Usage: bash mutate_cut_tail.sh        exit 0 iff the five identities pass and all 32 mutants are killed (10 of the cut-tail rule, 20 of D1, 2 of D2)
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
try() {   # try <place> <id> <description> <file> <old> <new> [<old2> <new2>]  ('' old = the identity)
    local place="$1" id="$2" d="$3" f="$4" old="$5" new="$6" out rc
    fresh
    [ -z "${old}" ] || edit "${S}/r/${f}" "${old}" "${new}" || { echo "  [FAIL] ${place}/${id}: the anchor is missing"; TOTAL=$((TOTAL + 1)); return; }
    [ -z "${7:-}" ] || edit "${S}/r/${f}" "$7" "$8" || { echo "  [FAIL] ${place}/${id}: the second anchor is missing"; TOTAL=$((TOTAL + 1)); return; }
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
# --- Francesco's decision D1 (2026-10-12, "R0542 seduta b: D1 a"): picocom's own header and closing block are removed, exact text, only at the start and
# at the end. Four mutants per place (five places: board_compare.sh, the grammar checker, the sitting rule's first reader and its two second readers):
# EH the header matched by its first line alone, ET the closing block by its last line alone (text that is not exactly picocom's is stripped),
# HS the header found anywhere, TE the closing block found anywhere (strips elsewhere than the start and the end). Each must make that place's selftest FAIL.
PYEH='all(pc_line_ok(i, ls[h0 + i]) for i in range(len(PC_HDR)))'
PYET='[x.rstrip("\r") for x in ls[t0 + 1:t0 + 4]] == PC_TRL'
PYHS='h0 = 0 '
PYTE='t0 = len(ls) - 5 '
for place in gr py; do
    f="tests/check_cores_log_grammar.sh"; [ "${place}" = py ] && f="${REL}/cores_sitting_rule.py"
    try "${place}" EH "header matched by its first line alone" "${f}" "${PYEH}" 'pc_line_ok(0, ls[h0])'
    try "${place}" ET "closing block matched by its last line alone" "${f}" "${PYET}" 'ls[t0 + 3].rstrip("\r") == PC_TRL[2]'
    try "${place}" HS "header found anywhere" "${f}" "${PYHS}" 'h0 = next((j for j in range(len(ls)) if ls[j].rstrip("\r") == PC_HDR[0]), 0) #'
    try "${place}" TE "closing block found anywhere" "${f}" "${PYTE}" 't0 = next((j - 1 for j in range(len(ls)) if ls[j].rstrip("\r") == PC_TRL[0]), len(ls) - 5) #' \
        'and ls[t0 + 4:] == [""]:' ':'
done
read -r -d '' SHET <<'EOS'
"$(sed -n "${e},$((e + 2))p" "${f}")" = "$(printf '%s\n%s\n%s' "Terminating..." "Skipping tty reset..." "Thanks for using picocom")"
EOS
for place in bc b2 c2; do
    case "${place}" in bc) f=tools/board_compare.sh;; b2) f="${REL}/cores_sitting_rule_b2.sh";; c2) f="${REL}/cores_sitting_rule_c2.sh";; esac
    try "${place}" EH "header matched by its first line alone" "${f}" 'cmp -s - <(pc_header "${port}")' 'grep -qx "picocom v3.1"'
    try "${place}" ET "closing block matched by its last line alone" "${f}" "${SHET}" '"$(sed -n "$((e + 2))p" "${f}")" = "Thanks for using picocom"'
    try "${place}" HS "header found anywhere" "${f}" '    s=1 ' '    s=$(grep -an -m1 "^picocom v3.1$" "${f}" | cut -d: -f1); s=${s:-1} #'
    try "${place}" TE "closing block found anywhere" "${f}" '    e=$((nl - 2)) ' '    e=$(grep -an -m1 "^Terminating\.\.\.$" "${f}" | cut -d: -f1); e=${e:-$((nl - 2))} #'
done
# D2 (the same day, "D2 ripeti"): the [BH] streams are compared over each boot's valid prefix, so one boot's transport damage is damage, not a stream difference
try py D2 "the [BH] lines compared beyond the valid prefix" "${REL}/cores_sitting_rule.py" 'b["bh"] = b["bh"][:b["n"] or 0]' 'b["bh"] = b["bh"]'
try b2 D2 "the [BH] lines compared beyond the valid prefix" "${REL}/cores_sitting_rule_b2.sh" 'head -n "${nv}" "${X}/bh${i}" > "${X}/bhv${i}"' 'cp "${X}/bh${i}" "${X}/bhv${i}"'
echo "mutate_cut_tail: ${KILLED}/${TOTAL} mutants killed; ${IDOK}/5 identity selftests pass"
[ "${KILLED}" -eq "${TOTAL}" ] && [ "${TOTAL}" -eq 32 ] && [ "${IDOK}" -eq 5 ]
