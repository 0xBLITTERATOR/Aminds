#!/usr/bin/env bash
# run_det_fh.sh - R0581 Gate 3 (specs/full_height.txt revision 3, section 3, T-TDET; FH-3.1). Model in force: Opus 5.5.
#   usage: run_det_fh.sh <libaminds_machine.a>
# test_det_fh.c against the REAL driver (scratch copy, common_fh.sh) and the REAL machine library: in-clock against the presentation log drained in 1, 7, 64
# and 1,024-line batches and interleaved with a second buffer, at the tall frame, three margins, LACE clear and set, two ROMs. Built without and with AM_CORES_FLIP.
# -Wno-unused-function: R0528's synth_rom.h defines recipes this test does not use (R0550's run_copy_range.sh builds the same way).
set -u
LIB="${1:?usage: run_det_fh.sh <libaminds_machine.a>}"
source "$(dirname "${BASH_SOURCE[0]}")/common_fh.sh"
rc=0
for V in "std:" "flip:-DAM_CORES_FLIP -DAM_CORES_FLIP_CUT"; do
    name="${V%%:*}"; def="${V#*:}"; d="${X}/${name}"; build_driver "${d}"
    gcc -std=gnu11 -O2 -Wall -Wextra -Werror -Wno-unused-function ${def} -I"${d}" -I"${INC}" -I"${SRC}" -I"${R0550H}" -o "${d}/t" "${HERE}/test_det_fh.c" "${d}/am_fb_rpi4.c" "${LIB}" -lm 2> "${d}/build.err" \
        || { echo "[FAIL] build ${name}"; head -12 "${d}/build.err"; rc=1; continue; }
    echo "--- ${name}"
    "${d}/t" || rc=1
done
[ "${rc}" = 0 ] && echo "run_det_fh: PASS" || echo "run_det_fh: FAIL"
exit "${rc}"
