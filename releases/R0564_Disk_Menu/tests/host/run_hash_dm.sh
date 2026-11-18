#!/usr/bin/env bash
# run_hash_dm.sh - R0564 T-HASH (spec revision 3, 10.2): test_dm_hash.c against the REAL am_fb_rpi4.c (R0550's build_driver), built with
# -DAM_CORES_FRAME_HASH -DAMINDS_DISK_MENU, without and with -DAM_CORES_FLIP. Usage: bash run_hash_dm.sh
set -u
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/../../../R0550_Presented_Area/tests/host/common.sh"
rc=0
for V in "std:" "flip:-DAM_CORES_FLIP"; do
    name="${V%%:*}"; def="${V#*:}"; d="${X}/${name}"
    build_driver "${d}" ""
    gcc ${CFLAGS_COMMON} ${def} -DAM_CORES_FRAME_HASH -DAMINDS_DISK_MENU=1 -I"${d}" -I"${INC}" -I"${SRC}" -I"${ROOT}/releases/R0550_Presented_Area/tests/host" -I"${HERE}" \
        -o "${d}/t" "${HERE}/test_dm_hash.c" "${d}/am_fb_rpi4.c" "${SRC}/am_menu_font.c" || { echo "[FAIL] build ${name}"; rc=1; continue; }
    echo "--- ${name}"; "${d}/t" || rc=1
done
[ "${rc}" = 0 ] && echo "run_hash_dm: PASS" || echo "run_hash_dm: FAIL"
exit "${rc}"
