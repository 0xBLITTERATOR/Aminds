#!/usr/bin/env bash
# run_fh_panel.sh - R0581 Gate 3 (ADR-0058 A6, RATIFIED 2026-12-06; specs/full_height.txt revision 3, section 3): T-TPANEL,
# the panel on the tall and 512 frames with the real font. Model in force: Opus 5.5. Builds test_fh_panel.c against the REAL src/hal/rpi4/am_fb_rpi4.c
# (scratch copy, common_fh.sh's substitutions) with AMINDS_DISK_MENU and AM_EXT_DRIVES, without and with AM_CORES_FLIP (+ AM_CORES_FLIP_CUT).
# Usage: bash run_fh_panel.sh     exit 0 iff every case passes
set -u
source "$(dirname "${BASH_SOURCE[0]}")/common_fh.sh"
rc=0
for V in "menu:-DAMINDS_DISK_MENU=1 -DAM_EXT_DRIVES=1" "menuflip:-DAMINDS_DISK_MENU=1 -DAM_EXT_DRIVES=1 -DAM_CORES_FLIP -DAM_CORES_FLIP_CUT"; do
    name="${V%%:*}"; def="${V#*:}"
    d="${X}/${name}"; build_driver "${d}"
    echo "--- build ${name} ${def}"
    gcc ${CFLAGS_COMMON} ${def} -I"${d}" -I"${INC}" -I"${SRC}" -I"${R0550H}" -o "${d}/t" "${HERE}/test_fh_panel.c" "${d}/am_fb_rpi4.c" "${SRC}/am_menu_font.c" 2> "${d}/build.err" || { echo "[FAIL] build ${name}"; head -20 "${d}/build.err"; rc=1; continue; }
    "${d}/t" || rc=1
done
[ "${rc}" = 0 ] && echo "run_fh_panel: PASS" || echo "run_fh_panel: FAIL"
exit "${rc}"
