#!/usr/bin/env bash
# run_clean_cells.sh - R0582 Gate 3 (ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)", L1; specs/clean_core2.md revision 3,
# CC-15.2 T-RANGE, CC-15.14 (a), CC-6, CC-7). Model in force: Opus 5.5. Builds test_clean_cells.c against the REAL headers (src/hal/rpi4/smp_flip_cells.h through
# am_fb_rpi4.h, the flip build's view: AM_CORES_FLIP and AM_CORES_FLIP_CUT) under -std=c17 -O2 -Wall -Wextra -Werror and -fsanitize=undefined
# -fno-sanitize-recover=all (a shift by an index >= 32 aborts), and runs it. R0582_SRC points at another tree's src/hal/rpi4 (the mutants' copies).
# R0582_MUT_CFLAGS is appended to the command line by mutate_clean_cells.sh alone (-Wno-error: a mutant must be killed by a CHECK, UBSan or a _Static_assert,
# never by a warning the mutation happens to raise).
# Usage: bash run_clean_cells.sh      exit 0 iff it builds and every check passes.
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
SRC="${R0582_SRC:-${ROOT}/src/hal/rpi4}"
X="$(mktemp -d "${TMPDIR:-/tmp}/r0582_cells.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
gcc -std=c17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -DAM_CORES_FLIP -DAM_CORES_FLIP_CUT ${R0582_MUT_CFLAGS:-} \
    -I"${SRC}" -I"${ROOT}/include" -o "${X}/t" "${HERE}/test_clean_cells.c" > "${X}/build.log" 2>&1 \
    || { echo "[FAIL] run_clean_cells: the build failed"; head -20 "${X}/build.log"; exit 1; }
"${X}/t"; rc=$?
[ "${rc}" = 0 ] && echo "run_clean_cells: PASS" || echo "run_clean_cells: FAIL (rc ${rc})"
exit "${rc}"
