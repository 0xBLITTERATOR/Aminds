#!/usr/bin/env bash
# run_clean_fh.sh - R0581 Gate 3 (ADR-0058 A6.D4, RATIFIED 2026-12-06; specs/full_height.txt revision 3, section 3): T-TCLEAN. Model in force: Opus 5.5.
# Builds test_clean_fh.c against the REAL src/hal/rpi4/am_fb_rpi4.c with common_fh.sh's cache-maintenance seam (build_driver <dir> clean), three times:
# without AM_CORES_FLIP; with AM_CORES_FLIP and AM_CORES_FLIP_CUT; and the latter with AMINDS_DISK_MENU and AM_EXT_DRIVES (the menu-open invariant, with
# the real font). Usage: bash run_clean_fh.sh     exit 0 iff every case passes
set -u
source "$(dirname "${BASH_SOURCE[0]}")/common_fh.sh"
rc=0
for V in "std:" "flip:-DAM_CORES_FLIP -DAM_CORES_FLIP_CUT" "menuflip:-DAMINDS_DISK_MENU=1 -DAM_EXT_DRIVES=1 -DAM_CORES_FLIP -DAM_CORES_FLIP_CUT"; do
    name="${V%%:*}"; def="${V#*:}"
    d="${X}/${name}"; build_driver "${d}" clean
    echo "--- build ${name} ${def}"
    extra=""; case "${def}" in *DISK_MENU*) extra="${SRC}/am_menu_font.c";; esac
    gcc ${CFLAGS_COMMON} ${def} -I"${d}" -I"${INC}" -I"${SRC}" -I"${R0550H}" -o "${d}/t" "${HERE}/test_clean_fh.c" "${d}/am_fb_rpi4.c" ${extra} 2> "${d}/build.err" || { echo "[FAIL] build ${name}"; head -20 "${d}/build.err"; rc=1; continue; }
    "${d}/t" || rc=1
done
[ "${rc}" = 0 ] && echo "run_clean_fh: PASS" || echo "run_clean_fh: FAIL"
exit "${rc}"
