#!/usr/bin/env bash
# run_hash_va.sh - R0579 Gate 3 (specs/visible_area.txt 3, T-HASH). Model in force: Opus 5.5. The real driver (scratch copy) with -DAM_CORES_FRAME_HASH
# -DAM_CORES_FLIP and the real board_hash.c; the harness is test_hash_va.c (R0542's test_bf_e2e.c did not run). Usage: bash run_hash_va.sh
set -u
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
d="${X}/h"; build_driver "${d}"
gcc ${CFLAGS_COMMON} -DAM_CORES_FLIP -DAM_CORES_FRAME_HASH -I"${d}" -I"${INC}" -I"${SRC}" -I"${R0550H}" -o "${d}/t" "${HERE}/test_hash_va.c" "${d}/am_fb_rpi4.c" "${SRC}/board_hash.c" "${ROOT}/src/hal/am_input_record.c" 2> "${d}/build.err" \
    || { echo "[FAIL] build"; head -12 "${d}/build.err"; exit 1; }
"${d}/t" && echo "run_hash_va: PASS" || { echo "run_hash_va: FAIL"; exit 1; }
