# common.sh - R0579 Gate 3 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; specs/visible_area.txt section 3).
# Model in force: Opus 5.5. Sourced by run_*.sh. Sets ROOT, HERE, X (scratch dir), SRC, INC, R0550H and defines build_driver <dir>.
# R0550's discipline (releases/R0550_Presented_Area/tests/host/common.sh), reused, not edited: the scratch copy of the REAL driver with
#   (1) R0546's `mrs %0, cntpct_el0` -> `cntvct_el0` (this host traps EL0 reads of the physical counter), asserted to apply exactly once;
#   (2) the mailbox seam: `static int mbox_call(void)` becomes a forwarder to am_test_mbox (R0550's fake firmware, fake_fw.h, included from R0550's
#       directory, not copied), the real body kept, unused; asserted once.
# R0579_SRC / R0579_INC point at another tree (a base export, for the RED run on the unchanged tree).
HERE="$(cd "$(dirname "${BASH_SOURCE[1]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
[ "$(uname -m)" = aarch64 ] || { echo "[FAIL] an aarch64 host is required (the driver's cache maintenance is AArch64)"; exit 2; }
export TMPDIR="${TMPDIR:-/tmp}"
X="$(mktemp -d "${TMPDIR}/r0579_host.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
SRC="${R0579_SRC:-${ROOT}/src/hal/rpi4}"
INC="${R0579_INC:-${ROOT}/include}"
R0550H="${ROOT}/releases/R0550_Presented_Area/tests/host"
once() { [ "$(grep -c -F -- "$1" "$2")" = 1 ] || { echo "[FAIL] the substitution '$1' did not apply exactly once in $2"; exit 2; }; }
build_driver() {   # $1 = dir for the scratch copy
    local d="$1"; mkdir -p "${d}"
    cp "${SRC}/am_fb_rpi4.h" "${d}/am_fb_rpi4.h"
    sed 's/mrs %0, cntpct_el0/mrs %0, cntvct_el0/' "${SRC}/am_fb_rpi4.c" > "${d}/am_fb_rpi4.c"
    once 'cntvct_el0' "${d}/am_fb_rpi4.c"
    sed -i 's/^static int mbox_call(void)$/static int mbox_call_hw(void) __attribute__((unused)); static int mbox_call(void) { extern int am_test_mbox(volatile uint32_t *); return am_test_mbox(g_mbox); } static int mbox_call_hw(void)/' "${d}/am_fb_rpi4.c"
    once 'return am_test_mbox(g_mbox);' "${d}/am_fb_rpi4.c"
}
CFLAGS_COMMON="-std=c17 -O2 -Wall -Wextra -Werror"
