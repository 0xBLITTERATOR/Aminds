#!/usr/bin/env bash
# run_hash_test.sh - R0550 Gate 3 (specs/presented_area.md 2, T-HASH). Model in force: Sonnet 5.5. The real driver (scratch copy) with
# -DAM_CORES_FRAME_HASH -DAM_CORES_FLIP and the real board_hash.c; the harness is test_hash_unchanged.c (R0542's test_bf_e2e.c was not needed).
set -u
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
d="${X}/h"; build_driver "${d}" ""
gcc ${CFLAGS_COMMON} -DAM_CORES_FLIP -DAM_CORES_FRAME_HASH -I"${d}" -I"${INC}" -I"${SRC}" -I"${HERE}" -o "${d}/t" "${HERE}/test_hash_unchanged.c" "${d}/am_fb_rpi4.c" "${SRC}/board_hash.c" "${ROOT}/src/hal/am_input_record.c" || { echo "[FAIL] build"; exit 1; }
"${d}/t" && echo "run_hash_test: PASS" || { echo "run_hash_test: FAIL"; exit 1; }
