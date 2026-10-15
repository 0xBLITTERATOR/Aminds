#!/usr/bin/env bash
# run_fb_flip_core_test.sh - R0546 Gate 3 part A (specs/flip_core.md 3.3, 6.1, 14 C-B5): builds test_fb_flip_core.c against the REAL
# src/hal/rpi4/am_fb_rpi4.c with -DAM_CORES_FLIP on an aarch64 Linux host and runs it. One substitution, in a scratch copy of the driver only:
# the publication stamp's `mrs %0, cntpct_el0` reads cntvct_el0 instead, because this host traps EL0 reads of the physical counter (measured:
# SIGILL) and allows the virtual one; nothing else of the driver is changed and no mailbox call is reached. Usage: bash run_fb_flip_core_test.sh
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
[ "$(uname -m)" = aarch64 ] || { echo "[FAIL] an aarch64 host is required (the driver's cache maintenance is AArch64)"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0546_fbtest.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
sed 's/mrs %0, cntpct_el0/mrs %0, cntvct_el0/' "${ROOT}/src/hal/rpi4/am_fb_rpi4.c" > "${X}/am_fb_rpi4.c"
[ "$(grep -c 'cntvct_el0' "${X}/am_fb_rpi4.c")" = 1 ] || { echo "[FAIL] the one counter substitution did not apply exactly once"; exit 2; }
gcc -std=c17 -O2 -Wall -Wextra -Werror -DAM_CORES_FLIP -I"${ROOT}/include" -I"${ROOT}/src/hal/rpi4" -o "${X}/t" "${HERE}/test_fb_flip_core.c" "${X}/am_fb_rpi4.c" || { echo "[FAIL] build"; exit 2; }
"${X}/t"
