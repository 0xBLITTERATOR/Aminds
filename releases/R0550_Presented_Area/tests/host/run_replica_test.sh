#!/usr/bin/env bash
# run_replica_test.sh - R0550 Gate 3 (specs/presented_area.md 2, T-REPLICA; Gate 2 C9). Model in force: Sonnet 5.5.
# Extracts, with awk, from src/hal/rpi4/main.c the text of efficient_on_line and lut_on_line (from `^static void <name>(` to the FIRST `^}`) and
# g_rpo_lut / fill_rpo_lut, into a scratch include; THE EXTRACTION IS ASSERTED, NOT TRUSTED (C9): for each function the text (i) ends with a line that
# is exactly `}` at column 0 and has exactly one column-0 `}` line, (ii) has balanced braces with comments stripped, (iii) is longer than 30 lines,
# (iv) names am_fb_rpi4_pres_first( and am_fb_rpi4_pres_cols(; fill_rpo_lut has one column-0 `}` and g_rpo_lut is one line. Then builds
# test_replicas.c against the real driver (scratch copy) and runs it. R0550_MAIN names another main.c (the mutants).
# R0579: A5 replaced this rule (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; R0579 specs/visible_area.txt 4,
# VA-2.8): a replica composes the row from its head and its tail, so (iv) now requires am_fb_rpi4_pres_first(, am_fb_rpi4_head_cols( and
# am_fb_rpi4_tail_cols( (the helpers the shipped sink reads; pres_cols is the rectangle's width, which no sink needs: the head and the tail bound
# every store). An older release's assertion amended in place because a ratified rule changed.
set -u
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
MAIN="${R0550_MAIN:-${SRC}/main.c}"
fail() { echo "[FAIL] extraction: $*"; exit 2; }
extract_fn() {   # $1 name -> text on stdout
    awk -v n="$1" 'index($0, "static void " n "(") == 1 {p=1} p {print} p && /^}$/ {exit}' "${MAIN}"
}
INC="${X}/replicas.inc"; : > "${INC}"
grep -E '^static uint32_t g_rpo_lut\[4096\];$' "${MAIN}" >> "${INC}"; [ "$(grep -c . "${INC}")" = 1 ] || fail "g_rpo_lut is not exactly one line"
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
        printf '%s\n' "${t}" | grep -q 'am_fb_rpi4_pres_first(' && printf '%s\n' "${t}" | grep -q 'am_fb_rpi4_head_cols(' && printf '%s\n' "${t}" | grep -q 'am_fb_rpi4_tail_cols(' \
            || fail "${fn}: does not name am_fb_rpi4_pres_first(, am_fb_rpi4_head_cols( and am_fb_rpi4_tail_cols( (R0579: A5 replaced this rule)"
    fi
    printf '%s\n' "${t}" >> "${INC}"
done
echo "extraction: ok (g_rpo_lut, fill_rpo_lut, efficient_on_line, lut_on_line; $(wc -l < "${INC}") lines)"
rc=0
for V in "std:" "flip:-DAM_CORES_FLIP"; do
    name="${V%%:*}"; def="${V#*:}"; d="${X}/${name}"; build_driver "${d}" ""
    gcc ${CFLAGS_COMMON} ${def} -DR0550_REPLICAS_INC="\"${INC}\"" -I"${d}" -I"${INC%/*}" -I"${ROOT}/include" -I"${SRC}" -I"${HERE}" -o "${d}/t" "${HERE}/test_replicas.c" "${d}/am_fb_rpi4.c" || { echo "[FAIL] build ${name}"; rc=1; continue; }
    "${d}/t" || rc=1
done
[ "${rc}" = 0 ] && echo "run_replica_test: PASS" || echo "run_replica_test: FAIL"
exit "${rc}"
