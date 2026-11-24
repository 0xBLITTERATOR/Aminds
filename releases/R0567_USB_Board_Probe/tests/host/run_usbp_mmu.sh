#!/usr/bin/env bash
# run_usbp_mmu.sh - R0567 Gate 3, T-MMU (spec 11, 10.6; AT-6). Model in force: Opus 5.5. Extracts mmu.c's tables (extract_mmu_tables.sh),
# builds test_usbp_mmu.c twice (-DAM_USB_PROBE and without), and requires: each build's own assertions; the two dumps differ in exactly
# g_level2_top[490] and g_level1[24]; VA_BITS and TCR_VALUE equal as text in the two preprocessed views (R-SMP-MAPCOUPLE's re-check).
# Usage: bash run_usbp_mmu.sh [<repo root>]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="${1:-$(cd "${HERE}/../../../.." && pwd)}"
X="$(mktemp -d "${TMPDIR:-/tmp}/r0567_mmu.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
bash "${HERE}/extract_mmu_tables.sh" "${ROOT}/src/hal/rpi4/mmu.c" "${X}/mmu_tables.inc" || { echo "[FAIL] T-MMU: the extraction"; exit 1; }
rc=0
for V in off on; do
    def=""; [ "${V}" = on ] && def="-DAM_USB_PROBE=1"
    cc -std=c17 -O2 -Wall -Wextra -Werror -Wno-unused-function ${def} -DR0567_MMU_INC="\"${X}/mmu_tables.inc\"" -I"${ROOT}/src/hal/rpi4" \
        -o "${X}/t_${V}" "${HERE}/test_usbp_mmu.c" || { echo "[FAIL] T-MMU: build ${V}"; rc=1; continue; }
    "${X}/t_${V}" > "${X}/dump_${V}.txt" || rc=1
    printf '#include "%s"\nVA_BITS_IS VA_BITS\nTCR_IS TCR_VALUE\n' "${X}/mmu_tables.inc" > "${X}/q_${V}.c"
    cc -E -P ${def} -I"${ROOT}/src/hal/rpi4" -include "${ROOT}/src/hal/rpi4/mmu.h" $( [ "${V}" = on ] && echo -include "${ROOT}/src/hal/rpi4/pcie_rpi4.h" ) \
        "${X}/q_${V}.c" 2>/dev/null | grep -E '^(VA_BITS_IS|TCR_IS) ' > "${X}/tcr_${V}.txt"
done
[ "${rc}" = 0 ] || { echo "[FAIL] T-MMU: a build's own assertions"; exit 1; }
d="$(diff "${X}/dump_off.txt" "${X}/dump_on.txt" | grep -E '^>' | sed 's/^> //' | awk '{print $1" "$2}' | tr '\n' ' ' | sed 's/ $//')"
if [ "${d}" = "L1 24 L2 490" ]; then echo "  [PASS] T-MMU: the option-on tables differ from the option-off tables in exactly g_level1[24] and g_level2_top[490] (1,024 entries compared)"
else echo "  [FAIL] T-MMU: the tables differ in {${d}}, want exactly g_level1[24] and g_level2_top[490]"; rc=1; fi
if [ -s "${X}/tcr_off.txt" ] && [ "$(wc -l < "${X}/tcr_off.txt")" = 2 ] && cmp -s "${X}/tcr_off.txt" "${X}/tcr_on.txt"; then
    echo "  [PASS] T-MMU: VA_BITS and TCR_VALUE are equal as text in the two preprocessed views ($(tr '\n' ' ' < "${X}/tcr_off.txt" | cut -c1-90)...)"
else echo "  [FAIL] T-MMU: VA_BITS or TCR_VALUE differ between the views (or were not found)"; rc=1; fi
[ "${rc}" = 0 ] && echo "T-MMU: PASS" || echo "T-MMU: FAIL"
exit "${rc}"
