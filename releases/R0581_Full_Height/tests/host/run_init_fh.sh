#!/usr/bin/env bash
# run_init_fh.sh - R0581 Gate 3 (ADR-0058 A6, RATIFIED 2026-12-06; specs/full_height.txt revision 3, section 3): T-TINIT I1 .. I11b,
# the REAL init against R0550's fake firmware. Model in force: Opus 5.5. Builds test_init_fh.c against the REAL src/hal/rpi4/am_fb_rpi4.c
# (scratch copy, common_fh.sh's substitutions) twice: without AM_CORES_FLIP, and with AM_CORES_FLIP and AM_CORES_FLIP_CUT (the shipped image's pair).
# Usage: bash run_init_fh.sh     exit 0 iff every case passes
set -u
source "$(dirname "${BASH_SOURCE[0]}")/common_fh.sh"
rc=0
for V in "std:" "flip:-DAM_CORES_FLIP -DAM_CORES_FLIP_CUT"; do
    name="${V%%:*}"; def="${V#*:}"
    d="${X}/${name}"; build_driver "${d}"
    echo "--- build ${name} ${def}"
    gcc ${CFLAGS_COMMON} ${def} -I"${d}" -I"${INC}" -I"${SRC}" -I"${R0550H}" -o "${d}/t" "${HERE}/test_init_fh.c" "${d}/am_fb_rpi4.c" 2> "${d}/build.err" || { echo "[FAIL] build ${name}"; head -20 "${d}/build.err"; rc=1; continue; }
    "${d}/t" || rc=1
done
[ "${rc}" = 0 ] && echo "run_init_fh: PASS" || echo "run_init_fh: FAIL"
exit "${rc}"
