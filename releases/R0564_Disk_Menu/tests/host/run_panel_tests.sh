#!/usr/bin/env bash
# run_panel_tests.sh - R0564 T-PANEL (spec revision 3, 10.2): test_dm_panel.c against the REAL src/hal/rpi4/am_fb_rpi4.c (R0550's
# common.sh build_driver: the scratch copy with its two host substitutions), three builds (standard, AM_CORES_FLIP, AM_CORES_FLIP with
# 2,560 rows), all with AMINDS_DISK_MENU; and, for each, the same file against the BASE driver pinned by hash (ref/am_fb_rpi4_base.{c,h},
# the files at a2b1e900) without the option: the closed scenarios' row hashes of the two must be equal.
# Usage: bash run_panel_tests.sh        exit 0 iff every build passes and every closed hash equals the base's
set -u
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/../../../R0550_Presented_Area/tests/host/common.sh"
R0550H="${ROOT}/releases/R0550_Presented_Area/tests/host"
REALSRC="${SRC}"
rc=0
sha() { sha256sum "$1" | cut -d' ' -f1; }
[ "$(sha "${HERE}/ref/am_fb_rpi4_base.c")" = 63fff8849b6f7b1c6c6756a5981eb5423f326fa2509724a02b238fb82d56dde8 ] \
 && [ "$(sha "${HERE}/ref/am_fb_rpi4_base.h")" = c68ebafde9559f877765c8a3de33d3d0f013e3d8aedf99e4539589e620d68fc8 ] \
 || { echo "[FAIL] the pinned base copies ref/am_fb_rpi4_base.{c,h} do not have the sha256 of a2b1e900's files"; exit 1; }
echo "[PASS] the base driver copies are pinned (sha256 of a2b1e900's am_fb_rpi4.c and .h)"
mkdir -p "${X}/basesrc"; cp "${HERE}/ref/am_fb_rpi4_base.c" "${X}/basesrc/am_fb_rpi4.c"; cp "${HERE}/ref/am_fb_rpi4_base.h" "${X}/basesrc/am_fb_rpi4.h"
for V in "std:" "flip:-DAM_CORES_FLIP" "flip2560:-DAM_CORES_FLIP"; do
    name="${V%%:*}"; def="${V#*:}"; r2=""; [ "${name}" = flip2560 ] && r2=rows2560
    SRC="${X}/basesrc"; build_driver "${X}/${name}_base" "${r2}"; SRC="${REALSRC}"
    build_driver "${X}/${name}_new" "${r2}"
    echo "--- build ${name} ${def}"
    gcc ${CFLAGS_COMMON} ${def} -I"${X}/${name}_base" -I"${INC}" -I"${REALSRC}" -I"${R0550H}" -I"${HERE}" -o "${X}/${name}_base/t" "${HERE}/test_dm_panel.c" "${X}/${name}_base/am_fb_rpi4.c" \
        || { echo "[FAIL] build ${name} (base)"; rc=1; continue; }
    gcc ${CFLAGS_COMMON} ${def} -DAMINDS_DISK_MENU=1 -I"${X}/${name}_new" -I"${INC}" -I"${REALSRC}" -I"${R0550H}" -I"${HERE}" -o "${X}/${name}_new/t" "${HERE}/test_dm_panel.c" "${X}/${name}_new/am_fb_rpi4.c" "${REALSRC}/am_menu_font.c" \
        || { echo "[FAIL] build ${name} (menu)"; rc=1; continue; }
    "${X}/${name}_base/t" "${X}/${name}_base.hash" || { echo "[FAIL] ${name}: the base build"; rc=1; }
    "${X}/${name}_new/t" "${X}/${name}_new.hash" || rc=1
    if cmp -s "${X}/${name}_base.hash" "${X}/${name}_new.hash"; then
        echo "[PASS] ${name}: the $(wc -l < "${X}/${name}_new.hash") closed scenarios' row hashes equal the base driver's"
    else echo "[FAIL] ${name}: the closed scenarios differ from the base driver's"; diff "${X}/${name}_base.hash" "${X}/${name}_new.hash" | head -5; rc=1; fi
done
[ "${rc}" = 0 ] && echo "run_panel_tests: PASS" || echo "run_panel_tests: FAIL"
exit "${rc}"
