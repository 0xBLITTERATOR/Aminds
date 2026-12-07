# common_fh.sh - R0581 Gate 3 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)";
# specs/full_height.txt revision 3, section 3). Model in force: Opus 5.5. Sourced by run_*.sh. Sets ROOT, HERE, X (scratch dir), SRC, INC, R0550H and
# defines build_driver <dir> [clean]. R0550's and R0579's discipline (releases/R0579_Visible_Area/tests/host/common.sh), reused, not edited: the scratch copy of
# the REAL driver with
#   (1) R0546's `mrs %0, cntpct_el0` -> `cntvct_el0` (this host traps EL0 reads of the physical counter), asserted to apply exactly once;
#   (2) the mailbox seam: `static int mbox_call(void)` becomes a forwarder to am_test_mbox (R0550's fake firmware, fake_fw.h, included from R0550's
#       directory, not copied), the real body kept, unused; asserted once;
#   (3) with the second argument "clean" (T-TCLEAN only): THE CACHE-MAINTENANCE SEAM - every `dc cvac, %0` statement of the driver becomes a call to
#       am_test_clean(p) (the test records the cleaned lines), asserted to apply exactly three times (fb_clean_lines, fb_clean_lines_nohook, am_fb_rpi4_flush).
#       [AMENDED BY NAME, R0582 (ADR-0084 Amendment A-4.D1, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; L1; releases/R0582_Clean_Core2/
#       specs/clean_core2.md CC-15.12 row 7): fb_clean_lines_nohook is removed (the publication cleans nothing; core 2 cleans), so the seam applies exactly
#       TWO times (fb_clean_lines, am_fb_rpi4_flush).]
# R0581_SRC / R0581_INC point at another tree (a base export, for the RED run on the unchanged tree; and the mutants' copies).
HERE="$(cd "$(dirname "${BASH_SOURCE[1]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
[ "$(uname -m)" = aarch64 ] || { echo "[FAIL] an aarch64 host is required (the driver's cache maintenance is AArch64)"; exit 2; }
export TMPDIR="${TMPDIR:-/tmp}"
X="$(mktemp -d "${TMPDIR}/r0581_host.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
SRC="${R0581_SRC:-${ROOT}/src/hal/rpi4}"
INC="${R0581_INC:-${ROOT}/include}"
R0550H="${ROOT}/releases/R0550_Presented_Area/tests/host"
once() { [ "$(grep -c -F -- "$1" "$2")" = 1 ] || { echo "[FAIL] the substitution '$1' did not apply exactly once in $2"; exit 2; }; }
build_driver() {   # $1 = dir for the scratch copy; $2 = "clean" for the cache-maintenance seam
    local d="$1"; mkdir -p "${d}"
    cp "${SRC}/am_fb_rpi4.h" "${d}/am_fb_rpi4.h"
    sed 's/mrs %0, cntpct_el0/mrs %0, cntvct_el0/' "${SRC}/am_fb_rpi4.c" > "${d}/am_fb_rpi4.c"
    once 'cntvct_el0' "${d}/am_fb_rpi4.c"
    sed -i 's/^static int mbox_call(void)$/static int mbox_call_hw(void) __attribute__((unused)); static int mbox_call(void) { extern int am_test_mbox(volatile uint32_t *); return am_test_mbox(g_mbox); } static int mbox_call_hw(void)/' "${d}/am_fb_rpi4.c"
    once 'return am_test_mbox(g_mbox);' "${d}/am_fb_rpi4.c"
    if [ "${2:-}" = clean ]; then
        sed -i 's/__asm__ volatile("dc cvac, %0" :: "r"(p) : "memory");/{ extern void am_test_clean(uintptr_t); am_test_clean(p); }/' "${d}/am_fb_rpi4.c"
        [ "$(grep -c -F 'am_test_clean(p);' "${d}/am_fb_rpi4.c")" = 2 ] || { echo "[FAIL] the clean seam did not apply exactly two times (AMENDED BY NAME, R0582: three before)"; exit 2; }
        [ "$(grep -c -F 'volatile("dc cvac' "${d}/am_fb_rpi4.c")" = 0 ] || { echo "[FAIL] a dc cvac statement survived the clean seam"; exit 2; }   # comments that name the instruction are not statements
    fi
}
CFLAGS_COMMON="-std=c17 -O2 -Wall -Wextra -Werror"
