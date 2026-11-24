#!/usr/bin/env bash
# run_usbp_mbox.sh - R0567 Gate 3, T-MBOX (spec 11). Model in force: Opus 5.5. R0550's harness by inclusion
# (releases/R0550_Presented_Area/tests/host/common.sh: build_driver, the scratch copy of am_fb_rpi4.c with mbox_call forwarded to
# am_test_mbox). Two builds, both -DAM_USB_PROBE: without and with AM_CORES_FLIP (the transport's refusal after the handover).
# Usage: bash run_usbp_mbox.sh
set -u
ME="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
source "${ME}/../../../R0550_Presented_Area/tests/host/common.sh"
rc=0
for V in "std:" "flip:-DAM_CORES_FLIP"; do
    name="${V%%:*}"; def="${V#*:}"
    d="${X}/${name}"; build_driver "${d}" ""
    echo "--- build ${name} -DAM_USB_PROBE ${def}"
    gcc ${CFLAGS_COMMON} -DAM_USB_PROBE ${def} -I"${d}" -I"${INC}" -I"${SRC}" -o "${d}/t" "${ME}/test_usbp_mbox.c" "${d}/am_fb_rpi4.c" \
        || { echo "[FAIL] build ${name}"; rc=1; continue; }
    "${d}/t" || rc=1
done
[ "${rc}" = 0 ] && echo "run_usbp_mbox: PASS" || echo "run_usbp_mbox: FAIL"
exit "${rc}"
