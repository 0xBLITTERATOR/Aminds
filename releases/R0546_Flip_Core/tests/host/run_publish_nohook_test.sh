#!/usr/bin/env bash
# run_publish_nohook_test.sh - R0546 Gate 3 part C (finding B1-HANG; "R0546: correzione D9; poi release per il livello 2", Francesco 2026-10-31):
# builds test_publish_nohook.c against the REAL src/hal/rpi4/am_fb_rpi4.c on an aarch64 Linux host, twice: with AM_CORES_FLIP AM_CORES_FLIP_CUT
# (expect 0 wait-hook calls in the publication) and with AM_CORES_FLIP alone (expect 20), under -Wall -Wextra -Werror. The one substitution of
# run_fb_flip_core_test.sh (part A) in a scratch copy of the driver: the publication stamp's cntpct_el0 read becomes cntvct_el0 (this host traps
# EL0 reads of the physical counter). Then ONE MUTANT, in another scratch copy: the publication's clean switched back to fb_clean_lines in the cut
# build, which must make the CUT case fail (20 calls, not 0). Scratch under TMPDIR, removed on exit.
# Usage: bash run_publish_nohook_test.sh     exit 0 iff both builds pass and the mutant is killed. Not in `verify` (release-local: OB-5).
# [R0546 Gate 5: registered in `verify` at the freeze.]
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
[ "$(uname -m)" = aarch64 ] || { echo "[FAIL] an aarch64 host is required (the driver's cache maintenance is AArch64)"; exit 2; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0546_pubnohook.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
echo "=== R0546 run_publish_nohook_test.sh: the publication's clean and the wait hook, by behaviour (part C) ==="
sed 's/mrs %0, cntpct_el0/mrs %0, cntvct_el0/' "${ROOT}/src/hal/rpi4/am_fb_rpi4.c" > "${X}/am_fb_rpi4.c"
[ "$(grep -c 'cntvct_el0' "${X}/am_fb_rpi4.c")" = 1 ] || { echo "[FAIL] the one counter substitution did not apply exactly once"; exit 2; }
FAIL=0
run() {   # run <tag> <driver> <expect> [-D...]
    local tag="$1" drv="$2" exp="$3"; shift 3
    gcc -std=c17 -O2 -Wall -Wextra -Werror "$@" -DEXPECT_HOOK_CALLS="${exp}" -I"${ROOT}/include" -I"${ROOT}/src/hal/rpi4" -o "${X}/t_${tag}" \
        "${HERE}/test_publish_nohook.c" "${drv}" > "${X}/b_${tag}.log" 2>&1 || { echo "  [FAIL] ${tag}: build: $(head -3 "${X}/b_${tag}.log")"; return 2; }
    "${X}/t_${tag}"
}
run cut "${X}/am_fb_rpi4.c" 0 -DAM_CORES_FLIP -DAM_CORES_FLIP_CUT || FAIL=1
run nocut "${X}/am_fb_rpi4.c" 20 -DAM_CORES_FLIP || FAIL=1
mkdir -p "${X}/m"
sed 's/        fb_clean_lines_nohook((uintptr_t)fb->base   \/\* R0546 part C/        fb_clean_lines((uintptr_t)fb->base   \/* R0546 part C/' "${X}/am_fb_rpi4.c" > "${X}/m/am_fb_rpi4.c"
if cmp -s "${X}/am_fb_rpi4.c" "${X}/m/am_fb_rpi4.c"; then echo "  [FAIL] the mutant could not be planted"; FAIL=1
else
    # the mutant leaves fb_clean_lines_nohook unused: -Wno-unused-function so that it builds and the count, not the compiler, kills it
    if run mut "${X}/m/am_fb_rpi4.c" 0 -DAM_CORES_FLIP -DAM_CORES_FLIP_CUT -Wno-unused-function > "${X}/mut.out" 2>&1; then echo "  [FAIL] mutant 'the publication's clean calls fb_clean_lines in the cut build' SURVIVED"; FAIL=1
    else echo "  [PASS] mutant 'the publication's clean calls fb_clean_lines in the cut build' KILLED: $(grep -m1 'CUT:' "${X}/mut.out" | sed 's/^ *//')"; fi
fi
echo "run_publish_nohook_test: $([ "${FAIL}" -eq 0 ] && echo 'ALL PASS' || echo 'FAILURES above')"
exit "${FAIL}"
