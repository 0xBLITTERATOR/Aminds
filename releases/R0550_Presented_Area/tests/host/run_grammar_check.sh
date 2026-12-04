#!/usr/bin/env bash
# run_grammar_check.sh - R0550 Gate 3 (specs/presented_area.md 3, T-GRAM; Gate 2 C9). Model in force: Sonnet 5.5.
# The boot lines the REAL am_fb_rpi4_geom_print produces (every form, every tail) are inserted, one at a time and before the first status line, into a real
# committed capture (R0543's r0543_2_f_sota.log, the method of R0546's old_grammars_on_flip.sh, which is run unedited on each); every checker (R0535's,
# R0539's, R0542's, R0543's, R0546's) must give the same verdict on the capture with the line, original and flip-core twin, as on the capture without it.
# A line `[R0550] presented area:` with extra fields is also accepted (the prefix is the contract).
# R0579: A5 replaced this rule (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; R0579 specs/visible_area.txt 4,
# VA-6.1): the prefix is now [R0579] (the [R0550] line is retired), so the extra-fields line carries it; the real function's lines are VA-6.2's forms.
# R0579's own run_grammar_va.sh inserts all ten of its forms; this file keeps its cases. Amended in place.
set -u
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
CAP="${ROOT}/releases/R0543_Cores_Default_Flip/tests/target/r0543_2_f_sota.log"
OLD="${ROOT}/releases/R0546_Flip_Core/tests/host/old_grammars_on_flip.sh"
d="${X}/g"; build_driver "${d}" ""
gcc ${CFLAGS_COMMON} -DAM_CORES_FLIP -I"${d}" -I"${INC}" -I"${SRC}" -I"${HERE}" -o "${d}/geom_lines" "${HERE}/geom_lines.c" "${d}/am_fb_rpi4.c" || { echo "[FAIL] build"; exit 2; }
"${d}/geom_lines" > "${X}/lines.txt"
echo "$(head -1 "${X}/lines.txt" | cut -d' ' -f1,2) ... $(wc -l < "${X}/lines.txt") lines from the real function"
echo "[R0579] presented area: 672 x 512 (periods 242..913) extra=1 more fields here" >> "${X}/lines.txt"   # R0579: A5 replaced this rule (the prefix)
verdicts() { bash "${OLD}" "$1" 2>&1 | sed -n 's/.*\[\(PASS\|FAIL\)\] \(R[0-9]*\).s checker: .*(rc \([0-9]*\)).*/\2=\3/p;s/.*\[FAIL\] \(R[0-9]*\).s checker: rc \([0-9]*\) on the original, \([0-9]*\) on.*/\1=\2\/\3/p' | tr '\n' ' '; }
base="$(verdicts "${CAP}")"; echo "baseline (no R0550 line): ${base}"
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
[ "${rc}" = 0 ] && echo "run_grammar_check: PASS" || echo "run_grammar_check: FAIL"
exit "${rc}"
