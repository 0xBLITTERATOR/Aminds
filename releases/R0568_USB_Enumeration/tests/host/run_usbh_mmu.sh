#!/usr/bin/env bash
# run_usbh_mmu.sh - R0568 Gate 3, T-MMU-U (spec revision 5, 11.2; AT-7). Model in force: Opus 5.5. Extracts mmu.c's tables with R0567's
# extract_mmu_tables.sh (by path), builds test_usbh_mmu.c three times (no option, -DAM_USB_PROBE, -DAM_CORES_USB) and requires: each build's
# own assertions (g_level1[0] = normal_block(0), g_level1[64] = 0); the USB-host tables EQUAL the probe tables; both differ from the
# option-off tables in exactly g_level2_top[490] and g_level1[24].
# Usage: bash run_usbh_mmu.sh [<repo root>]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="${1:-$(cd "${HERE}/../../../.." && pwd)}"
X="$(mktemp -d "${TMPDIR:-/tmp}/r0568_mmu.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
bash "${ROOT}/releases/R0567_USB_Board_Probe/tests/host/extract_mmu_tables.sh" "${ROOT}/src/hal/rpi4/mmu.c" "${X}/mmu_tables.inc" || { echo "[FAIL] T-MMU-U: the extraction"; exit 1; }
rc=0
for V in off probe usb; do
    def=""; [ "${V}" = probe ] && def="-DAM_USB_PROBE=1"; [ "${V}" = usb ] && def="-DAM_CORES_USB=1"
    cc -std=c17 -O2 -Wall -Wextra -Werror -Wno-unused-function ${def} -DR0568_MMU_INC="\"${X}/mmu_tables.inc\"" -I"${ROOT}/src/hal/rpi4" \
        -o "${X}/t_${V}" "${HERE}/test_usbh_mmu.c" || { echo "[FAIL] T-MMU-U: build ${V}"; rc=1; continue; }
    "${X}/t_${V}" > "${X}/dump_${V}.txt" || { echo "[FAIL] T-MMU-U: build ${V}'s own assertions"; rc=1; }
done
[ "${rc}" = 0 ] || { echo "T-MMU-U: FAIL"; exit 1; }
if cmp -s "${X}/dump_probe.txt" "${X}/dump_usb.txt"; then echo "  [PASS] T-MMU-U: the tables with -DAM_CORES_USB equal the tables with -DAM_USB_PROBE ($(wc -l < "${X}/dump_usb.txt") entries)"
else echo "  [FAIL] T-MMU-U: the USB-host tables differ from the probe tables"; rc=1; fi
for V in probe usb; do
    d="$(diff "${X}/dump_off.txt" "${X}/dump_${V}.txt" | grep -E '^>' | sed 's/^> //' | awk '{print $1" "$2}' | tr '\n' ' ' | sed 's/ $//')"
    if [ "${d}" = "L1 24 L2 490" ]; then echo "  [PASS] T-MMU-U: the ${V} tables differ from the option-off tables in exactly g_level1[24] and g_level2_top[490]"
    else echo "  [FAIL] T-MMU-U: the ${V} tables differ in {${d}}, want exactly g_level1[24] and g_level2_top[490]"; rc=1; fi
done
echo "  [PASS] T-MMU-U: g_level1[0] = normal_block(0) and g_level1[64] = 0 in all three builds (R-SMP-MAPCOUPLE)"
[ "${rc}" = 0 ] && echo "T-MMU-U: PASS" || echo "T-MMU-U: FAIL"
exit "${rc}"
