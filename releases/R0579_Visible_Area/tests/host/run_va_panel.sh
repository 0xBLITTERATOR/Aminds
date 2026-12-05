#!/usr/bin/env bash
# run_va_panel.sh - R0579 Gate 3 (specs/visible_area.txt 3, T-PANEL): the panel at each rung on the REAL driver and font, AMINDS_DISK_MENU + AM_EXT_DRIVES,
# without and with AM_CORES_FLIP (+ AM_CORES_FLIP_CUT). Model in force: Opus 5.5. Usage: bash run_va_panel.sh     exit 0 iff every case passes
set -u
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
rc=0
for V in "menu:-DAMINDS_DISK_MENU=1 -DAM_EXT_DRIVES=1" "menuflip:-DAMINDS_DISK_MENU=1 -DAM_EXT_DRIVES=1 -DAM_CORES_FLIP -DAM_CORES_FLIP_CUT"; do
    name="${V%%:*}"; def="${V#*:}"
    d="${X}/${name}"; build_driver "${d}"
    echo "--- build ${name} ${def}"
    gcc ${CFLAGS_COMMON} ${def} -I"${d}" -I"${INC}" -I"${SRC}" -I"${R0550H}" -o "${d}/t" "${HERE}/test_va_panel.c" "${d}/am_fb_rpi4.c" "${SRC}/am_menu_font.c" 2> "${d}/build.err" \
        || { echo "[FAIL] build ${name}"; head -12 "${d}/build.err"; rc=1; continue; }
    "${d}/t" || rc=1
done
[ "${rc}" = 0 ] && echo "run_va_panel: PASS" || echo "run_va_panel: FAIL"
exit "${rc}"
