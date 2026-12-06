#!/usr/bin/env bash
# run_grammar_va.sh - R0579 Gate 3 (specs/visible_area.txt 3, T-GRAM; VA-6.1; R0550's run_grammar_check.sh method). Model in force: Opus 5.5.
# The boot lines the REAL am_fb_rpi4_geom_print produces (every form of VA-6.2, every tail; geom_lines_va.c) are inserted, one at a time and before the
# first status line, into a real committed capture (R0543's r0543_2_f_sota.log) on which R0546's old_grammars_on_flip.sh is run unedited (it runs
# R0535's, R0539's, R0542's, R0543's and R0546's checkers on the capture AND on its flip-core synthetic twin): every checker must give the same verdict
# with the line as without it. A line `[R0579] presented area:` with extra fields is also accepted (the prefix is the contract).
set -u
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
CAP="${ROOT}/releases/R0543_Cores_Default_Flip/tests/target/r0543_2_f_sota.log"
OLD="${ROOT}/releases/R0546_Flip_Core/tests/host/old_grammars_on_flip.sh"
d="${X}/g"; build_driver "${d}"
gcc ${CFLAGS_COMMON} -DAM_CORES_FLIP -I"${d}" -I"${INC}" -I"${SRC}" -I"${R0550H}" -o "${d}/geom_lines" "${HERE}/geom_lines_va.c" "${d}/am_fb_rpi4.c" || { echo "[FAIL] build"; exit 2; }
"${d}/geom_lines" > "${X}/lines.txt"
# R0581: A6 replaced this rule (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06; FH-6.1, specs/full_height.txt section 4): the real function prints the
# prefix [R0581] ("[R0579] presented area:" is retired with the code that printed it), so the ten forms are counted, and the extra-fields line written, with it;
# R0581's own run_grammar_fh.sh runs the same method on its nineteen forms. Was: '^\[R0579\] presented area: ' and an [R0579] extra-fields line.
grep -c '^\[R0581\] presented area: ' "${X}/lines.txt" | grep -qx 10 || { echo "[FAIL] the real function did not print the ten [R0581] forms"; exit 2; }
echo "$(wc -l < "${X}/lines.txt") lines from the real function"
echo "[R0581] presented area: 784 x 512 (periods 186..969) extra=1 more fields here" >> "${X}/lines.txt"
verdicts() { bash "${OLD}" "$1" 2>&1 | sed -n 's/.*\[\(PASS\|FAIL\)\] \(R[0-9]*\).s checker: .*(rc \([0-9]*\)).*/\2=\3/p;s/.*\[FAIL\] \(R[0-9]*\).s checker: rc \([0-9]*\) on the original, \([0-9]*\) on.*/\1=\2\/\3/p' | tr '\n' ' '; }
base="$(verdicts "${CAP}")"; echo "baseline (no R0579 line): ${base}"
[ -n "${base}" ] || { echo "[FAIL] no verdicts read from old_grammars_on_flip.sh"; exit 2; }
rc=0; n=0
while IFS= read -r line; do
    n=$((n+1))
    python3 -I -B - "${CAP}" "${X}/cap$n.log" "${line}" <<'PY'
import sys
src, out, line = sys.argv[1:4]
L = open(src, encoding="utf-8", errors="replace").read().split("\n"); res = []; done = False
for l in L:
    if not done and l.startswith("[R0449 KS] t="):
        res.append(line); done = True
    res.append(l)
assert done
open(out, "w", encoding="utf-8").write("\n".join(res))
PY
    v="$(verdicts "${X}/cap$n.log")"
    if [ "${v}" = "${base}" ]; then echo "  [PASS] line $n: every checker gives its baseline verdict on the original and the flip twin: $(printf '%s' "${line}" | cut -c1-90)..."
    else echo "  [FAIL] line $n: verdicts '${v}' differ from the baseline '${base}': ${line}"; rc=1; fi
done < "${X}/lines.txt"
[ "${rc}" = 0 ] && echo "run_grammar_va: PASS" || echo "run_grammar_va: FAIL"
exit "${rc}"
