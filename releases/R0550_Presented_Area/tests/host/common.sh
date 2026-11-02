# common.sh - R0550 Gate 3: the scratch copy of the driver for the host tests. Model in force: Sonnet 5.5.
# Sourced by run_*.sh. Sets ROOT, HERE, X (scratch dir) and defines build_driver <flip|std> [rows2560].
#   Substitutions in the SCRATCH copy only (the production file carries no #ifdef for them), each asserted to apply exactly once:
#   (1) R0546's `mrs %0, cntpct_el0` -> `cntvct_el0` (this host traps EL0 reads of the physical counter);
#   (2) the mailbox seam (Gate 2 C4 (a)): `static int mbox_call(void)` becomes a forwarder to am_test_mbox, the real body kept, unused;
#   (3) [D4 (b) variant only] the one `#define AM_FB_RPI4_WIDE_ROWS` line of the scratch copy of am_fb_rpi4.h reads NMAX * H (2,560).
HERE="$(cd "$(dirname "${BASH_SOURCE[1]}")" && pwd)"; ROOT="$(cd "${HERE}/../../../.." && pwd)"
[ "$(uname -m)" = aarch64 ] || { echo "[FAIL] an aarch64 host is required (the driver's cache maintenance is AArch64)"; exit 2; }
export TMPDIR="${TMPDIR:-/tmp}"
X="$(mktemp -d "${TMPDIR}/r0550_host.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
SRC="${R0550_SRC:-${ROOT}/src/hal/rpi4}"
INC="${R0550_INC:-${ROOT}/include}"
once() { [ "$(grep -c -F -- "$1" "$2")" = 1 ] || { echo "[FAIL] the substitution '$1' did not apply exactly once in $2"; exit 2; }; }
build_driver() {   # $1 = dir for the scratch copy; $2 = "rows2560" or ""
    local d="$1"; mkdir -p "${d}"
    cp "${SRC}/am_fb_rpi4.h" "${d}/am_fb_rpi4.h"
    sed 's/mrs %0, cntpct_el0/mrs %0, cntvct_el0/' "${SRC}/am_fb_rpi4.c" > "${d}/am_fb_rpi4.c"
    once 'cntvct_el0' "${d}/am_fb_rpi4.c"
    sed -i 's/^static int mbox_call(void)$/static int mbox_call_hw(void) __attribute__((unused)); static int mbox_call(void) { extern int am_test_mbox(volatile uint32_t *); return am_test_mbox(g_mbox); } static int mbox_call_hw(void)/' "${d}/am_fb_rpi4.c"
    once 'return am_test_mbox(g_mbox);' "${d}/am_fb_rpi4.c"
    if [ "$2" = rows2560 ]; then
        sed -i 's/^#define AM_FB_RPI4_WIDE_ROWS .*$/#define AM_FB_RPI4_WIDE_ROWS   (AM_FB_RPI4_FC_NMAX * AM_FB_RPI4_REQ_HEIGHT)/' "${d}/am_fb_rpi4.h"
        once '(AM_FB_RPI4_FC_NMAX * AM_FB_RPI4_REQ_HEIGHT)' "${d}/am_fb_rpi4.h"
    fi
}
CFLAGS_COMMON="-std=c17 -O2 -Wall -Wextra -Werror"
