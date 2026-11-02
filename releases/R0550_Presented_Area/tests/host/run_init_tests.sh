#!/usr/bin/env bash
# run_init_tests.sh - R0550 Gate 3 (specs/presented_area.md 2, T-INIT I1-I10; Gate 2 C4 option (a)): the REAL am_fb_rpi4_init against a fake firmware.
# Model in force: Sonnet 5.5. Three builds: no AM_CORES_FLIP (I1, I5, I6(i)); AM_CORES_FLIP (I1-I10); AM_CORES_FLIP with the D4 (b) request of 2,560
# rows (the scratch header's one #define line substituted). Usage: bash run_init_tests.sh
set -u
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
rc=0
for V in "std:" "flip:-DAM_CORES_FLIP" "flip2560:-DAM_CORES_FLIP"; do
    name="${V%%:*}"; def="${V#*:}"
    d="${X}/${name}"; [ "${name}" = flip2560 ] && build_driver "${d}" rows2560 || build_driver "${d}" ""
    echo "--- build ${name} ${def}"
    gcc ${CFLAGS_COMMON} ${def} -I"${d}" -I"${INC}" -I"${SRC}" -I"${HERE}" -o "${d}/t" "${HERE}/test_init_ladder.c" "${d}/am_fb_rpi4.c" || { echo "[FAIL] build ${name}"; rc=1; continue; }
    "${d}/t" || rc=1
done
[ "${rc}" = 0 ] && echo "run_init_tests: PASS" || echo "run_init_tests: FAIL"
exit "${rc}"
