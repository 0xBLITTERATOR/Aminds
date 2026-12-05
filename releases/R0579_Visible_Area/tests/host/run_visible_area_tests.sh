#!/usr/bin/env bash
# run_visible_area_tests.sh - R0579 Gate 3 (specs/visible_area.txt 3): T-GEOM T-WIDE T-MID T-STD T-TAIL-ORDER T-TAIL-ABSENT T-TAIL-SHORT T-LACE T-FLIP T-LADDER T-BOOT.
# Model in force: Opus 5.5. Builds test_visible_area.c against the REAL src/hal/rpi4/am_fb_rpi4.c (scratch copy, common.sh's substitutions) twice: without
# AM_CORES_FLIP, and with AM_CORES_FLIP and AM_CORES_FLIP_CUT (the shipped image's pair). Usage: bash run_visible_area_tests.sh     exit 0 iff every case passes
set -u
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
rc=0
for V in "std:" "flip:-DAM_CORES_FLIP -DAM_CORES_FLIP_CUT"; do
    name="${V%%:*}"; def="${V#*:}"
    d="${X}/${name}"; build_driver "${d}"
    echo "--- build ${name} ${def}"
    gcc ${CFLAGS_COMMON} ${def} -I"${d}" -I"${INC}" -I"${SRC}" -I"${R0550H}" -o "${d}/t" "${HERE}/test_visible_area.c" "${d}/am_fb_rpi4.c" 2> "${d}/build.err" || { echo "[FAIL] build ${name}"; head -12 "${d}/build.err"; rc=1; continue; }
    "${d}/t" || rc=1
done
[ "${rc}" = 0 ] && echo "run_visible_area_tests: PASS" || echo "run_visible_area_tests: FAIL"
exit "${rc}"
