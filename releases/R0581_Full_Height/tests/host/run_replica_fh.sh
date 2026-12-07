#!/usr/bin/env bash
# run_replica_fh.sh - R0581 Gate 3 (ADR-0058 A6, RATIFIED 2026-12-06; specs/full_height.txt revision 3, section 3, T-TREPLICA; FH-9.1). Model in force: Opus 5.5.
# R0550's and R0579's method (releases/R0579_Visible_Area/tests/host/run_replica_va.sh), reused, not edited: extracts, with awk, from src/hal/rpi4/main.c
# the text of efficient_on_line and lut_on_line (from `^static void <name>(` to the FIRST `^}`) and g_rpo_lut / fill_rpo_lut, into a scratch include.
# THE EXTRACTION IS ASSERTED, NOT TRUSTED: for each function (i) one column-0 `}` line, the last; (ii) braces balanced with comments stripped; (iii)
# longer than 30 lines; (iv) the helper names am_fb_rpi4_pres_first(, am_fb_rpi4_head_cols(, am_fb_rpi4_tail_cols( (R0579's) and
# am_fb_rpi4_first_line(, am_fb_rpi4_lines(, am_fb_rpi4_tall( (R0581's) present, am_fb_rpi4_pad_cols( absent. Then builds test_replicas_fh.c against
# the real driver (scratch copy) and runs it. R0581_MAIN names another main.c (the mutants).
set -u
source "$(dirname "${BASH_SOURCE[0]}")/common_fh.sh"
MAIN="${R0581_MAIN:-${SRC}/main.c}"
fail() { echo "[FAIL] extraction: $*"; exit 2; }
extract_fn() { awk -v n="$1" 'index($0, "static void " n "(") == 1 {p=1} p {print} p && /^}$/ {exit}' "${MAIN}"; }
RI="${X}/replicas.inc"; : > "${RI}"
grep -E '^static uint32_t g_rpo_lut\[4096\];$' "${MAIN}" >> "${RI}"; [ "$(grep -c . "${RI}")" = 1 ] || fail "g_rpo_lut is not exactly one line"
for fn in fill_rpo_lut efficient_on_line lut_on_line; do
    t="$(extract_fn "${fn}")"
    [ -n "${t}" ] || fail "${fn} not found"
    [ "$(printf '%s\n' "${t}" | tail -n 1)" = "}" ] || fail "${fn}: the last line is not a column-0 }"
    [ "$(printf '%s\n' "${t}" | grep -c '^}$')" = 1 ] || fail "${fn}: not exactly one column-0 } line"
    nopen=$(printf '%s\n' "${t}" | gcc -fpreprocessed -dD -E -P -x c - 2>/dev/null | tr -cd '{' | wc -c)
    nclose=$(printf '%s\n' "${t}" | gcc -fpreprocessed -dD -E -P -x c - 2>/dev/null | tr -cd '}' | wc -c)
    [ "${nopen}" = "${nclose}" ] && [ "${nopen}" -gt 0 ] || fail "${fn}: braces unbalanced (${nopen} open, ${nclose} close)"
    if [ "${fn}" != fill_rpo_lut ]; then
        [ "$(printf '%s\n' "${t}" | wc -l)" -gt 30 ] || fail "${fn}: shorter than 31 lines"
        for h in am_fb_rpi4_pres_first am_fb_rpi4_head_cols am_fb_rpi4_tail_cols am_fb_rpi4_first_line am_fb_rpi4_lines am_fb_rpi4_tall; do
            printf '%s\n' "${t}" | grep -q "${h}(" || fail "${fn}: does not name ${h}("
        done
        printf '%s\n' "${t}" | grep -q 'am_fb_rpi4_pad_cols(' && fail "${fn}: names am_fb_rpi4_pad_cols( (no sink writes the pad)"
    fi
    printf '%s\n' "${t}" >> "${RI}"
done
echo "extraction: ok (g_rpo_lut, fill_rpo_lut, efficient_on_line, lut_on_line; $(wc -l < "${RI}") lines)"
rc=0
for V in "std:" "flip:-DAM_CORES_FLIP -DAM_CORES_FLIP_CUT"; do
    name="${V%%:*}"; def="${V#*:}"; d="${X}/${name}"; build_driver "${d}"
    gcc ${CFLAGS_COMMON} ${def} -DR0581_REPLICAS_INC="\"${RI}\"" -I"${d}" -I"${INC}" -I"${SRC}" -I"${R0550H}" -o "${d}/t" "${HERE}/test_replicas_fh.c" "${d}/am_fb_rpi4.c" 2> "${d}/build.err" \
        || { echo "[FAIL] build ${name}"; head -12 "${d}/build.err"; rc=1; continue; }
    "${d}/t" || rc=1
done
[ "${rc}" = 0 ] && echo "run_replica_fh: PASS" || echo "run_replica_fh: FAIL"
exit "${rc}"
