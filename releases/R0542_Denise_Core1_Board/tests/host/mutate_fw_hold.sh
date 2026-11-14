#!/usr/bin/env bash
#
# mutate_fw_hold.sh - R0542 A1 (ADR-0081 Amendment A1 D18.1, D19, D21.2, D21.4 (iv), RATIFIED by Francesco 2026-10-12, "R0542 A1: A1-Q1 sì
# a tutti i gruppi; A1-Q2 a; A1-Q4 a."; specs/denise_core1_board.md 10.6 items 10 and 13): THE MUTANTS OF A1's TESTS. Each mutant must be
# KILLED BY ITS TARGET - the named check of the named test failing (a failure elsewhere, or a mutant that does not build, is not a kill).
#   the hold (test_den_worker_asm_w32, its configure-time statistics copy regenerated from the mutated wrapper; 400 fields of State of the
#   Art, which hold the title's first long steps - fewer than the test's 3,100, and said so; the identity runs the same two targets first):
#     H1 the hold removed (the call fw_hold(c) deleted)              target: --only hold, check (4a) "the hold ran and filled the queue"
#     H2 the hold's time bound removed (exits (b) and (c) disabled)  target: --only hook, check (5a) "under the host deadline hook no wait
#                                                                     stalled" (core 0's merge wait expires under Delta_h: a stall)
#     H3 the moved test removed                                     target: --only hold, check (4b) "every hold began with pub moved"
#                                                                     (the quiet-ended holds rise; both counts printed)
#   the depth's range assert (include/aminds/am_cores.h, gcc -fsyntax-only -DAM_CORES of src/machine/am_bus.c):
#     D1 AM_DEN_DEPTH=1u and D2 AM_DEN_DEPTH=257u                   target: the build fails with the assert's message; 2u, 32u, 256u and
#                                                                     the macro undefined compile (the controls); with the assert deleted
#                                                                     257u compiles (the assert is the killer)
#   the W image's define and token (src/hal/rpi4/CMakeLists.txt; check_cores_options.sh on the scratch tree):
#     W1 depth 256 on the W image (AM_DEN_DEPTH=32u removed)        target: check_cores_options.sh's W line
#     W2 the banner token removed                                   target: check_cores_options.sh's W line
#   the readers and the grammar (their self-tests):
#     R1 cores_sitting_rule.py b's "old W image" refusal removed    target: its --selftest's A1 cases
#     R2 cores_sitting_rule_b2.sh's refusal removed                 target: the same cases' second-reader verdict
#     R3 check_cores_log_grammar.sh's token rule removed            target: its --selftest's A1 cases
# The edits are made in a scratch copy of the tree (tracked and untracked-not-ignored files), configured once (Release); the working tree
# is never edited. Needs the Arm toolchain (check_cores_options.sh) and an aarch64 host for H1-H3 (elsewhere they print SKIPPED).
# Usage: bash mutate_fw_hold.sh [scratch-dir]     exit 0 iff every mutant is killed by its target and every identity and control holds.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"
S="${1:-${TMPDIR:-/tmp}/r0542_mutate_fw_hold}"
rm -rf "${S}"; mkdir -p "${S}/tree"; trap 'rm -rf "${S}"' EXIT
( cd "${ROOT}" && git ls-files -z --cached --others --exclude-standard | grep -zv -e '^golden/' -e '^logs/' | tar --null -T - -c ) | tar -x -C "${S}/tree"
T="${S}/tree"; R="${T}/releases/R0542_Denise_Core1_Board/tests/host"
export TMPDIR="${S}"
KILLED=0; TOTAL=0; BAD=0
edit() {   # edit <file> <old> <new>: the first occurrence must exist
    python3 -I -B -c 'import sys; p,o,n=sys.argv[1:4]; t=open(p).read(); assert o in t, ("anchor missing", o[:70]); open(p,"w").write(t.replace(o,n,1))' "$1" "$2" "$3"
}
verdict() {   # verdict <id> <description> <rc> <output> <target regex>: killed iff rc != 0 AND the target line failed
    local id="$1" d="$2" rc="$3" out="$4" pat="$5"
    TOTAL=$((TOTAL + 1))
    if [ "${rc}" -ne 0 ] && printf '%s\n' "${out}" | grep -E -q -- "${pat}"; then
        KILLED=$((KILLED + 1)); echo "  [KILLED] ${id} ${d}: $(printf '%s\n' "${out}" | grep -E -m1 -- "${pat}" | cut -c1-200)"
    else echo "  [SURVIVED] ${id} ${d} (rc ${rc}; the target /${pat}/ did not fail)"; fi
}
identity() {   # identity <description> <rc> <output>
    if [ "$2" -eq 0 ]; then echo "  [PASS] identity: $1"; else BAD=1; echo "  [FAIL] identity: $1: $(printf '%s\n' "$3" | grep -m1 '\[FAIL\]' | cut -c1-200)"; fi
}
echo "=== R0542 A1 mutate_fw_hold.sh: the mutants of the hold's test, the depth's range, the W define and token, the readers and the grammar ==="

# ---- the hold
FW="${T}/src/hal/rpi4/smp_den_worker_main_fw.c"; cp "${FW}" "${S}/fw.orig"
if [ "$(uname -m)" = aarch64 ] || [ "$(uname -m)" = arm64 ]; then
    cmake -S "${T}" -B "${S}/build" -DCMAKE_BUILD_TYPE=Release > "${S}/configure.log" 2>&1 || { echo "[FAIL] configure the scratch tree"; tail -5 "${S}/configure.log"; exit 2; }
    build() { cmake --build "${S}/build" -j4 --target test_den_worker_asm_w32 > "${S}/build.log" 2>&1; }
    W32="${S}/build/test_den_worker_asm_w32"
    export R0542_W32_FIELDS=400
    echo "  (the hold's runs: State of the Art, ${R0542_W32_FIELDS} fields - the title's first long steps - not the test's 3,100)"
    build || { echo "[FAIL] the scratch build"; tail -5 "${S}/build.log"; exit 2; }
    out="$("${W32}" --only hold 2>&1)"; identity "the hold's checks (3)-(4) on the tree as it is" $? "${out}"
    out="$("${W32}" --only hook 2>&1)"; identity "the deadline-hook checks (5) on the tree as it is" $? "${out}"
    holdmut() {   # holdmut <id> <description> <only> <target regex> <old> <new> [<old> <new> ...]
        local id="$1" d="$2" only="$3" pat="$4" ok=1; shift 4
        cp "${S}/fw.orig" "${FW}"
        while [ $# -ge 2 ]; do edit "${FW}" "$1" "$2" || ok=0; shift 2; done
        if [ "${ok}" -eq 1 ] && build; then out="$("${W32}" --only "${only}" 2>&1)"; verdict "${id}" "${d}" $? "${out}" "${pat}"
            echo "        $(printf '%s\n' "${out}" | grep -m1 -E '^  (H32|K32)' | sed 's/.*stall/stall/' | cut -c1-170)"
        else TOTAL=$((TOTAL + 1)); echo "  [FAIL] ${id}: the mutant did not build (not a kill)"; tail -3 "${S}/build.log"; fi
        cp "${S}/fw.orig" "${FW}"
    }
    holdmut H1 "the hold removed" hold '\[FAIL\] \(4a\)' '        fw_hold(c);
' ''
    # [R0555 / ADR-0085 D2, D3, D9.3 (RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, ..."): H2's kill was core 0's per-line merge wait expiring
    #  under Delta_h while an unbounded hold kept Denise; under ADR-0085 the merge waits only at a CLXDAT read, which State of the Art never
    #  executes, and the field-end wait is gone, so with the time bound removed the hold still ends at a full queue (exit (a)) and nothing
    #  stalls - H2 is not observable on this input. DECLARED here, counted apart, not a kill; the quiet exit's case under v2.2 (the merge at a
    #  read) is noted in R0555's implementation notes. Amended where it lives. Was: holdmut H2 ... target (5a).]
    echo "  [DECLARED] H2 the hold's time bound removed: not observable on State of the Art under ADR-0085 (no CLXDAT read, no field-end wait) - counted apart"
    holdmut H3 "the moved test removed" hold '\[FAIL\] \(4b\)' 'if (!moved || p <= r' 'if ((!moved && 0) || p <= r'
    build > /dev/null 2>&1 || true
    unset R0542_W32_FIELDS
else
    echo "  SKIPPED H1-H3: not an aarch64 host (the real assembly worker runs on aarch64 only)"
fi

# ---- the depth's range assert
cc_depth() { gcc -std=c11 -fsyntax-only -I "${T}/include" -DAM_CORES ${1:+-DAM_DEN_DEPTH=$1} "${T}/src/machine/am_bus.c" > "${S}/cc.log" 2>&1; }
for d in 2u 32u 256u ""; do
    if cc_depth "${d}"; then echo "  [PASS] control: AM_DEN_DEPTH=${d:-<undefined>} compiles"; else BAD=1; echo "  [FAIL] control: AM_DEN_DEPTH=${d:-<undefined>} does not compile: $(head -2 "${S}/cc.log")"; fi
done
for p in "D1 1u" "D2 257u"; do
    set -- ${p}
    cc_depth "$2"; rc=$?
    verdict "$1" "AM_DEN_DEPTH=$2 (outside [2, 256])" "${rc}" "$(cat "${S}/cc.log")" "AM_DEN_DEPTH: the working depth must be in \[2, AM_DEN_POOL\]"
done
cp "${T}/include/aminds/am_cores.h" "${S}/cores_h.orig"
edit "${T}/include/aminds/am_cores.h" '_Static_assert(AM_DEN_DEPTH >= 2u && AM_DEN_DEPTH <= AM_DEN_POOL,' '_Static_assert(1,'
if cc_depth 257u; then echo "  [PASS] control: with the range assert deleted AM_DEN_DEPTH=257u compiles (the assert is what kills D1/D2)"
else BAD=1; echo "  [FAIL] control: with the assert deleted 257u still fails: $(head -2 "${S}/cc.log")"; fi
cp "${S}/cores_h.orig" "${T}/include/aminds/am_cores.h"

# ---- the W image's define and token
CM="${T}/src/hal/rpi4/CMakeLists.txt"; cp "${CM}" "${S}/cm.orig"
out="$(bash "${R}/check_cores_options.sh" 2>&1)"; identity "check_cores_options.sh on the tree as it is" $? "${out}"
edit "${CM}" '        add_compile_definitions(AM_DEN_DEPTH=32u)' '        # MUTANT W1: the W image at depth 256'
out="$(bash "${R}/check_cores_options.sh" 2>&1)"; verdict W1 "depth 256 on the W image (the define removed)" $? "${out}" '\[FAIL\] W \(forced-wait'
cp "${S}/cm.orig" "${CM}"
edit "${CM}" '            string(APPEND _img_cfg " cores-depth=32")' '            # MUTANT W2: no token'
out="$(bash "${R}/check_cores_options.sh" 2>&1)"; verdict W2 "the W banner token removed" $? "${out}" '\[FAIL\] W \(forced-wait'
cp "${S}/cm.orig" "${CM}"

# ---- the readers and the grammar
RP="${R}/cores_sitting_rule.py"; cp "${RP}" "${S}/rp.orig"
B2="${R}/cores_sitting_rule_b2.sh"; cp "${B2}" "${S}/b2.orig"
GR="${T}/tests/check_cores_log_grammar.sh"; cp "${GR}" "${S}/gr.orig"
edit "${RP}" '        if b["role"] == "W" and not b["depth32"]:' '        if False:   # MUTANT R1'
out="$(python3 -I -B "${RP}" --selftest 2>&1)"; verdict R1 "the rule script's old-W-image refusal removed" $? "${out}" '\[FAIL\] selftest: A1: '
cp "${S}/rp.orig" "${RP}"
edit "${B2}" 'oldw = (r == "W" && !d32)' 'oldw = 0'
out="$(python3 -I -B "${RP}" --selftest 2>&1)"; verdict R2 "the second reader's old-W-image refusal removed" $? "${out}" '\[FAIL\] selftest: A1: .*the second reader (PASS|INVALID)'
cp "${S}/b2.orig" "${B2}"
edit "${GR}" '        if dep and not (cores and "cores-fw=on" in t and "cores-k=on" not in t and dep == ["cores-depth=32"]):' '        if False:   # MUTANT R3'
out="$(bash "${GR}" --selftest 2>&1)"; verdict R3 "the grammar's token rule removed" $? "${out}" '\[FAIL\] selftest: A1: '
cp "${S}/gr.orig" "${GR}"

echo "mutate_fw_hold: ${KILLED}/${TOTAL} killed, each by its target; identities and controls $([ "${BAD}" -eq 0 ] && echo 'all hold' || echo 'FAILED above')"
[ "${KILLED}" -eq "${TOTAL}" ] && [ "${BAD}" -eq 0 ]
