#!/usr/bin/env bash
# run_presented_area_tests.sh - R0550 Gate 3 (specs/presented_area.md 2): T-GEOM T-WIDE T-STD T-LACE T-SHORT T-GRANTW T-LADDER T-FLIP5W T-BOOT.
# Model in force: Sonnet 5.5. Builds test_presented_area.c against the REAL src/hal/rpi4/am_fb_rpi4.c (scratch copy, common.sh's substitutions)
# three times: without AM_CORES_FLIP; with it; with it and the D4 (b) request of 2,560 rows. R0550_SRC / R0550_INC point at another tree (a base export
# for the red run). Usage: bash run_presented_area_tests.sh
set -u
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
rc=0
for V in "std:" "flip:-DAM_CORES_FLIP" "flip2560:-DAM_CORES_FLIP"; do
    name="${V%%:*}"; def="${V#*:}"
    d="${X}/${name}"; [ "${name}" = flip2560 ] && build_driver "${d}" rows2560 || build_driver "${d}" ""
    echo "--- build ${name} ${def}"
    gcc ${CFLAGS_COMMON} ${def} -I"${d}" -I"${INC}" -I"${SRC}" -I"${HERE}" -o "${d}/t" "${HERE}/test_presented_area.c" "${d}/am_fb_rpi4.c" || { echo "[FAIL] build ${name}"; rc=1; continue; }
    "${d}/t" || rc=1
done
[ "${rc}" = 0 ] && echo "run_presented_area_tests: PASS" || echo "run_presented_area_tests: FAIL"
exit "${rc}"
