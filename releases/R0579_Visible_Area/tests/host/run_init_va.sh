#!/usr/bin/env bash
# run_init_va.sh - R0579 Gate 3 (specs/visible_area.txt 3, T-INIT I1-I13): the REAL am_fb_rpi4_init against R0550's fake firmware. Model in force: Opus 5.5.
# Two builds: no AM_CORES_FLIP (I12); AM_CORES_FLIP with AM_CORES_FLIP_CUT (I1-I11, I13). Usage: bash run_init_va.sh     exit 0 iff every case passes
set -u
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
rc=0
for V in "std:" "flip:-DAM_CORES_FLIP -DAM_CORES_FLIP_CUT"; do
    name="${V%%:*}"; def="${V#*:}"
    d="${X}/${name}"; build_driver "${d}"
    echo "--- build ${name} ${def}"
    gcc ${CFLAGS_COMMON} ${def} -I"${d}" -I"${INC}" -I"${SRC}" -I"${R0550H}" -o "${d}/t" "${HERE}/test_init_va.c" "${d}/am_fb_rpi4.c" 2> "${d}/build.err" || { echo "[FAIL] build ${name}"; head -12 "${d}/build.err"; rc=1; continue; }
    "${d}/t" || rc=1
done
[ "${rc}" = 0 ] && echo "run_init_va: PASS" || echo "run_init_va: FAIL"
exit "${rc}"
