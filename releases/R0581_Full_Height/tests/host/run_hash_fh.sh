#!/usr/bin/env bash
# run_hash_fh.sh - R0581 Gate 3 (ADR-0058 A6, RATIFIED 2026-12-06; specs/full_height.txt revision 3, section 3, T-THASH; FH-2.1, the board Oracle). Model in
# force: Opus 5.5. The real driver (scratch copy, common_fh.sh) with -DAM_CORES_FRAME_HASH -DAM_CORES_FLIP and the real board_hash.c; the harness is
# test_hash_fh.c (R0579's test_hash_va.c shape; R0542's test_bf_e2e.c did not run). Usage: bash run_hash_fh.sh     exit 0 iff every case passes
set -u
source "$(dirname "${BASH_SOURCE[0]}")/common_fh.sh"
d="${X}/h"; build_driver "${d}"
gcc ${CFLAGS_COMMON} -DAM_CORES_FLIP -DAM_CORES_FRAME_HASH -I"${d}" -I"${INC}" -I"${SRC}" -I"${R0550H}" -o "${d}/t" "${HERE}/test_hash_fh.c" "${d}/am_fb_rpi4.c" "${SRC}/board_hash.c" "${ROOT}/src/hal/am_input_record.c" 2> "${d}/build.err" \
    || { echo "[FAIL] build"; head -12 "${d}/build.err"; exit 1; }
"${d}/t" && echo "run_hash_fh: PASS" || { echo "run_hash_fh: FAIL"; exit 1; }
